#include "shooter/shoulder_camera.h"

#include "camera/steady_place.h"
#include "core.h"
#include "facts/title_facts.h"
#include "shooter/guest_trace.h"

#include <algorithm>
#include <cmath>

namespace c12 {
namespace {

using lucent::rotation::Matrix3;
using lucent::rotation::Vector3;

using psx::shoulder::Framing;
constexpr Framing kFree{.side = 0.42, .rise = 0.06, .back = 1.5};
constexpr Framing kAiming{.side = 0.36, .rise = 0.02, .back = 0.85};
constexpr double kCrouched = 0.5;

constexpr double kAimEase = 0.35;
constexpr int kArrivalTicks = 9;

Framing framed(double aimShare) {
  return {.side = std::lerp(kFree.side, kAiming.side, aimShare),
          .rise = std::lerp(kFree.rise, kAiming.rise, aimShare),
          .back = std::lerp(kFree.back, kAiming.back, aimShare)};
}

} // namespace

void ShoulderCamera::arrive(bool eased) {
  arrival_ = eased ? kArrivalTicks : 0;
}

void ShoulderCamera::forget() {
  *this = {};
}

void ShoulderCamera::shake(const Vector3 &offset) {
  shake_ = offset;
}

void ShoulderCamera::followHead(Core &core, std::uint32_t player) {
  const std::uint32_t place = player + kObjectTransform + kMatrixTranslation;
  const double eyeHeight = core.mem_r16s(core.mem_r32(player + kObjectClass) + kClassEyeHeight);
  const bool crouched = (core.mem_r32(core.mem_r32(player + kObjectActor) + kActorFlags) & kActorCrouched) != 0u;
  const auto word = [&core, place](std::uint32_t axis) {
    return static_cast<double>(static_cast<std::int32_t>(core.mem_r32(place + 4u * axis)));
  };
  rig_.follow({word(0), word(1) - eyeHeight * (crouched ? kCrouched : 1.0), word(2)}, eyeHeight);
}

void ShoulderCamera::place(
    Core &core, std::uint32_t player, std::uint32_t controller, const ViewAngles &view, bool aiming) {
  followHead(core, player);
  aimShare_ += ((aiming ? 1.0 : 0.0) - aimShare_) * kAimEase;
  const Matrix3 axes = viewAxes(view);
  const auto clearance = [&core, player](const Vector3 &from, const Vector3 &direction, double length, double margin) {
    const Vector3 to = psx::shoulder::pointAlong(from, direction, length + margin);
    const auto hit = traceWorld(core, from, to, kCameraRejects, 0u, true, player);
    return hit ? std::clamp(psx::shoulder::distanceBetween(from, hit->point) - margin, 0.0, length) : length;
  };
  Vector3 exact = rig_.stand(axes, framed(aimShare_), clearance);
  if (arrival_ > 0) {
    --arrival_;
    const double left = static_cast<double>(arrival_) / kArrivalTicks;
    const double share = left * left * (3.0 - 2.0 * left);
    for (std::uint32_t axis = 0; axis < exact.size(); ++axis) {
      exact[axis] = std::lerp(exact[axis], core.mem_r16s(controller + kCameraControllerPosition + 2u * axis), share);
    }
  }
  eye_ = steadiestPlace(axes, rig_.pivot(), exact);
  const std::uint32_t source = core.mem_r32(core.mem_r32(kCameraPointerAddress) + kCameraSourceTransform);
  writeView(core, source, view);
  for (std::uint32_t axis = 0; axis < eye_.size(); ++axis) {
    const auto whole = static_cast<std::int32_t>(std::lround(eye_[axis] + shake_[axis]));
    core.mem_w32(source + kMatrixTranslation + 4u * axis, static_cast<std::uint32_t>(whole));
  }
  shake_ = {};
}

} // namespace c12
