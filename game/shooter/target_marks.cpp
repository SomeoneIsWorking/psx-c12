#include "shooter/target_marks.h"

#include "core.h"
#include "facts/title_facts.h"
#include "game.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "runtime/session.h"
#include "shooter/guest_trace.h"

#include <array>
#include <cmath>

namespace c12 {
namespace {

constexpr const char *kOwner = "C-12 target marks";
constexpr std::uint32_t kFixedOne = 0x1000u;

// The guest words the element reads, as the shooter's view needs them while it draws.
class Lent {
public:
  Lent(Core &core, std::uint32_t address, std::uint32_t value)
      : core_(core), address_(address), before_(core.mem_r32(address)) {
    core.mem_w32(address, value);
  }
  ~Lent() {
    core_.mem_w32(address_, before_);
  }
  Lent(const Lent &) = delete;
  Lent &operator=(const Lent &) = delete;

private:
  Core &core_;
  std::uint32_t address_;
  std::uint32_t before_;
};

// The mode lets go of the view before the visor or a mounted gun takes it.
bool overShoulder(Core &core) {
  return shooterMode(core).pivot().has_value();
}

} // namespace

void TargetMarks::registerOverrides(Game &game) {
  psx::cpu::installNativeOverride(game.core, kVisorDrawTargetsAddress, "c12::TargetMarks", drawOverride);
  psx::cpu::installNativeOverride(game.core, kVisorDrawWarningsAddress, "c12::TargetMarks warnings", warningsOverride);
}

void TargetMarks::show(Core &core, bool wanted) {
  if (core.mem_r16(kVisorModeAddress) != 0u) {
    return;
  }
  const bool active = (core.mem_r32(kVisorTargetsFlagsAddress) & kHudElementActive) != 0u;
  if (active == wanted) {
    return;
  }
  const GuestCalls calls(core);
  psx::cpu::callGuestNow(core, kOwner, wanted ? kHudElementOpenAddress : kHudElementCloseAddress, kVisorTargetsElement);
  if (wanted) {
    const std::uint32_t flags = core.mem_r32(kHudTextCameraPointerAddress) + kCameraFlags;
    core.mem_w32(flags, core.mem_r32(flags) & ~1u); // the panel's text camera draws
  }
}

bool TargetMarks::panelHidden(Core &core) {
  return overShoulder(core) && core.mem_r32(kVisorTargetAddress) == 0u && core.mem_r16(kVisorPanelHeightAddress) == 0u;
}

void TargetMarks::drawOverride(Core *host) {
  Core &core = *host;
  const auto draw = [&core] {
    psx::cpu::callOriginalToReturn(
        core, kVisorDrawTargetsAddress, psx::cpu::ExecutionBudget::currentTurn(core), kOwner);
  };
  if (!overShoulder(core)) {
    draw();
    return;
  }
  // The guest looks from the camera, as from the visor; here what stands between it and Vaughan is no target.
  const std::uint32_t source = core.mem_r32(core.mem_r32(kCameraPointerAddress) + kCameraSourceTransform);
  const std::uint32_t place = source + kMatrixTranslation;
  const double past = shooterMode(core).targetsFrom();
  const auto from = [&core, source, place, past](std::uint32_t axis) {
    const double forward = core.mem_r16s(source + 6u * axis + 4u) / static_cast<double>(kFixedOne);
    return core.mem_r32(place + 4u * axis) +
           static_cast<std::uint32_t>(static_cast<std::int32_t>(std::lround(forward * past)));
  };
  const std::array<std::uint32_t, 3> start{from(0), from(1), from(2)};
  const Lent mode(core, kVisorModeAddress, (core.mem_r32(kVisorModeAddress) & 0xFFFF0000u) | kVisorModeWorn);
  const Lent crosshair(core, kVisorCrosshairAddress, static_cast<std::uint32_t>(kVisorCentreY << 16 | kVisorCentreX));
  const Lent direction(core, kVisorDirectionAddress, 0u);
  const Lent depth(core, kVisorDirectionAddress + 4u, kFixedOne);
  const Lent x(core, place, start[0]);
  const Lent y(core, place + 4u, start[1]);
  const Lent z(core, place + 8u, start[2]);
  draw();
}

// Low battery and low shield are the visor's to tell.
void TargetMarks::warningsOverride(Core *host) {
  Core &core = *host;
  if (!shooterMode(core).pivot()) {
    psx::cpu::callOriginalToReturn(
        core, kVisorDrawWarningsAddress, psx::cpu::ExecutionBudget::currentTurn(core), kOwner);
  }
}

} // namespace c12
