#include "replay/camera_motion.h"

#include "core.h"
#include "facts/title_facts.h"
#include "game.h"
#include "gte_control.h"
#include "native_dispatch.h"
#include "runtime/session.h"

#include <lucent/log.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>

namespace c12 {

namespace {

using lucent::rotation::Matrix3;
using lucent::rotation::Vector3;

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

Vector3 placeOf(const MatrixSample &matrix) {
  Vector3 out{};
  for (std::size_t axis = 0; axis < out.size(); ++axis) {
    out[axis] = static_cast<std::int32_t>(matrix.words[psx::gte::kRotationWords + axis]);
  }
  return out;
}

Matrix3 axesOf(const MatrixSample &matrix) {
  psx::gte::RotationWords words{};
  std::copy_n(matrix.words.begin(), words.size(), words.begin());
  return psx::present::rotationMatrix(words);
}

Vector3 between(const Vector3 &from, const Vector3 &to, float t) {
  Vector3 out{};
  for (std::size_t axis = 0; axis < out.size(); ++axis) {
    out[axis] = psx::present::lerpExact(from[axis], to[axis], t);
  }
  return out;
}

psx::gte::TranslationWords rounded(const Vector3 &place) {
  psx::gte::TranslationWords out{};
  for (std::size_t axis = 0; axis < out.size(); ++axis) {
    out[axis] = static_cast<std::uint32_t>(static_cast<std::int32_t>(std::nearbyint(place[axis])));
  }
  return out;
}

// `lookAt` from a camera at `camera`, in the camera's axes (the matrix's columns).
Vector3 seen(const Matrix3 &axes, const Vector3 &lookAt, const Vector3 &camera) {
  Vector3 out{};
  for (std::size_t column = 0; column < out.size(); ++column) {
    for (std::size_t row = 0; row < camera.size(); ++row) {
      out[column] += axes[row][column] * (lookAt[row] - camera[row]);
    }
  }
  return out;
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
  to_.reset();
  if (const std::uint32_t source = core.mem_r32(core.mem_r32(kCameraPointerAddress) + kCameraSourceTransform)) {
    View &view = to_.emplace(View{.source = MatrixSample::read(core, source)});
    view.controller = core.mem_r32(source - kRigSourceTransform + kRigController);
    for (std::uint32_t axis = 0; view.controller != 0u && axis < view.lookAt.size(); ++axis) {
      view.lookAt[axis] = core.mem_r16s(view.controller + kCameraControllerLookAt + 2u * axis);
    }
  }
  if (to_ && std::ranges::find(snapped_, to_->source.address) != snapped_.end()) {
    from_.reset();
  }
  snapped_.clear();
}

psx::gte::TranslationWords
CameraMotion::position(const View &from, const View &to, const psx::gte::RotationWords &shown, float t) {
  const Vector3 earlier = placeOf(from.source);
  const Vector3 later = placeOf(to.source);
  if (from.controller == 0u || from.controller != to.controller) {
    return rounded(between(earlier, later, t));
  }
  const Matrix3 axes = psx::present::rotationMatrix(shown);
  const Vector3 lookAt = between(from.lookAt, to.lookAt, t);
  const Vector3 wanted =
      between(seen(axesOf(from.source), from.lookAt, earlier), seen(axesOf(to.source), to.lookAt, later), t);
  // `seen` undone. The guest's rows are not quite of unit length, so their transpose does not undo them.
  const std::optional<Matrix3> undo = lucent::rotation::inverse(axes);
  if (!undo) {
    return rounded(between(earlier, later, t));
  }
  Vector3 exact = lookAt;
  for (std::size_t row = 0; row < exact.size(); ++row) {
    for (std::size_t column = 0; column < wanted.size(); ++column) {
      exact[row] -= (*undo)[column][row] * wanted[column];
    }
  }
  // The position is whole units, and half a unit aside is a pixel or more of a big picture. Of the whole places round
  // the exact one, the one that moves the look-at least across the view.
  Vector3 best = exact;
  double least = std::numeric_limits<double>::max();
  for (unsigned corner = 0; corner < 8u; ++corner) {
    Vector3 candidate{};
    for (std::size_t axis = 0; axis < candidate.size(); ++axis) {
      candidate[axis] = std::floor(exact[axis]) + ((corner >> axis) & 1u);
    }
    const Vector3 at = seen(axes, lookAt, candidate);
    const double aside = std::hypot(at[0] - wanted[0], at[1] - wanted[1]);
    if (aside < least) {
      least = aside;
      best = candidate;
    }
  }
  return rounded(best);
}

psx::present::MotionCount CameraMotion::write(psx::present::GuestRedraw &redraw, float t) const {
  // A cut, or another source (a scripted camera), is drawn as the later tick's.
  if (!to_ || !from_ || from_->source.address != to_->source.address) {
    return {.drawn = 1, .unpaired = 1};
  }
  MatrixSample::Words shown = to_->source.blended(from_->source, t);
  psx::gte::RotationWords rotation{};
  std::copy_n(shown.begin(), rotation.size(), rotation.begin());
  std::ranges::copy(position(*from_, *to_, rotation, t), shown.begin() + psx::gte::kRotationWords);
  to_->source.write(redraw, shown);
  return {.drawn = 1, .unpaired = 0};
}

} // namespace c12
