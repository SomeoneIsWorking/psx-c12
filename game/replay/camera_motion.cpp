#include "replay/camera_motion.h"

#include "core.h"
#include "facts/title_facts.h"
#include "game.h"
#include "native_dispatch.h"
#include "runtime/session.h"

#include <lucent/log.h>

#include <algorithm>
#include <cstdlib>

namespace c12 {

namespace {

constexpr std::uint32_t kArgument0 = 4;
constexpr std::uint32_t kArgument1 = 5;
constexpr std::uint32_t kArgument2 = 6;
constexpr std::uint32_t kReturnAddress = 31;

// Backstop for the cinema's keyed snaps: the dropship briefing's keyed camera moves at most 0x6F units a tick and its
// shot changes jump 0x1618 or more.
constexpr int kCinemaShotCutDistance = 0x400;

// The largest axis step from the three s16 at `from` to the three at `to`; `fromWords` reads `from` as s32.
int largestStep(Core &core, std::uint32_t from, bool fromWords, std::uint32_t to) {
  int largest = 0;
  for (std::uint32_t axis = 0; axis < 3; ++axis) {
    const int before = fromWords ? static_cast<std::int32_t>(core.mem_r32(from + 4u * axis))
                                 : static_cast<std::int16_t>(core.mem_r16(from + 2u * axis));
    const int after = static_cast<std::int16_t>(core.mem_r16(to + 2u * axis));
    largest = std::max(largest, std::abs(after - before));
  }
  return largest;
}

} // namespace

void CameraMotion::registerOverrides(Game &game) {
  psx::cpu::installNativeOverride(game.core, kCameraSnapAddress, "c12::CameraMotion snap", snapOverride);
  psx::cpu::installNativeOverride(
      game.core, kCameraPlaceAroundAddress, "c12::CameraMotion place around", placeAroundOverride);
}

void CameraMotion::cut(Core &core, std::uint32_t controller) {
  DrawReplay &replay = drawReplay(core);
  if (replay.frame().replaying()) {
    return;
  }
  const std::uint32_t source = core.mem_r32(controller + kCameraControllerRig) + kRigSourceTransform;
  lucent::debug("c12.cut",
                "camera cut of 0x{:08x} from 0x{:08x} at logic frame {}",
                source,
                core.r[kReturnAddress],
                core.game->timing.logicFrame);
  replay.camera().snapped_.push_back(source);
}

void CameraMotion::snapOverride(Core *host) {
  Core &core = *host;
  const std::uint32_t controller = core.r[kArgument0];
  const std::uint32_t lookAt = core.r[kArgument1];
  const std::uint32_t position = core.r[kArgument2];
  // A null look-at or position keeps the controller's own.
  const bool cinemaKey = core.r[kReturnAddress] == kCinemaCameraSnapReturn && lookAt != 0u && position != 0u;
  if (!cinemaKey ||
      std::max(largestStep(core, core.mem_r32(controller + kCameraControllerRig) + kRigPosition, true, position),
               largestStep(core, controller + kCameraControllerLookAt, false, lookAt)) > kCinemaShotCutDistance) {
    cut(core, controller);
  }
  psx::cpu::callOriginalToReturn(
      core, kCameraSnapAddress, psx::cpu::ExecutionBudget::currentTurn(core), "C-12 camera snap");
}

void CameraMotion::placeAroundOverride(Core *host) {
  Core &core = *host;
  cut(core, core.r[kArgument0]);
  psx::cpu::callOriginalToReturn(
      core, kCameraPlaceAroundAddress, psx::cpu::ExecutionBudget::currentTurn(core), "C-12 camera place around");
}

void CameraMotion::sample(Core &core) {
  from_ = to_;
  const std::uint32_t source = core.mem_r32(core.mem_r32(kCameraPointerAddress) + kCameraSourceTransform);
  to_ = source == 0u ? std::nullopt : std::optional(MatrixSample::read(core, source));
  if (to_ && std::ranges::find(snapped_, to_->address) != snapped_.end()) {
    from_.reset();
  }
  snapped_.clear();
}

psx::present::MotionCount CameraMotion::write(psx::present::GuestRedraw &redraw, float t) const {
  // A cut, or another source (a scripted camera), is drawn as the later tick's.
  if (!to_ || !from_ || from_->address != to_->address) {
    return {.drawn = 1, .unpaired = 1};
  }
  to_->writeBlended(redraw, *from_, t);
  return {.drawn = 1, .unpaired = 0};
}

} // namespace c12
