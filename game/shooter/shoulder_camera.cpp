#include "shooter/shoulder_camera.h"

#include "camera/steady_place.h"
#include "core.h"
#include "facts/title_facts.h"
#include "shooter/guest_trace.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <initializer_list>

namespace c12 {
namespace {

using lucent::rotation::Matrix3;
using lucent::rotation::Vector3;

// In his eye heights.
struct Framing {
  double side;
  double rise;
  double back;
};
constexpr Framing kFree{.side = 0.42, .rise = 0.06, .back = 1.5};
constexpr Framing kAiming{.side = 0.36, .rise = 0.02, .back = 0.85};
constexpr double kCrouched = 0.5;
constexpr double kWallMargin = 0.1;
constexpr double kHideWithin = 0.5;
constexpr double kShowBeyond = 0.6;

constexpr double kAimEase = 0.35;
constexpr double kHeadEase = 0.45;
constexpr double kReturnEase = 0.18; // from a wall; towards it the camera moves at once
constexpr int kArrivalTicks = 9;

Vector3 along(const Vector3 &from, const Vector3 &direction, double length) {
  Vector3 out = from;
  for (std::size_t axis = 0; axis < out.size(); ++axis) {
    out[axis] += direction[axis] * length;
  }
  return out;
}

Vector3 column(const Matrix3 &axes, std::size_t index) {
  return {axes[0][index], axes[1][index], axes[2][index]};
}

double distanceBetween(const Vector3 &a, const Vector3 &b) {
  return std::hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]);
}

double toward(double now, double wanted) {
  return wanted < now ? wanted : now + (wanted - now) * kReturnEase;
}

// How far a camera gets from `from` along `direction`, up to `length`, keeping `margin` off what it meets.
double clearance(
    Core &core, std::uint32_t player, const Vector3 &from, const Vector3 &direction, double length, double margin) {
  const auto hit = traceWorld(core, from, along(from, direction, length + margin), kCameraRejects, 0u, true, player);
  return hit ? std::clamp(distanceBetween(from, hit->point) - margin, 0.0, length) : length;
}

} // namespace

void ShoulderCamera::arrive(bool eased) {
  arrival_ = eased ? kArrivalTicks : 0;
}

void ShoulderCamera::forget() {
  const bool hidden = hidden_;
  *this = {};
  hidden_ = hidden;
}

void ShoulderCamera::shake(const Vector3 &offset) {
  shake_ = offset;
}

void ShoulderCamera::followHead(Core &core, std::uint32_t player) {
  const std::uint32_t place = player + kObjectTransform + kMatrixTranslation;
  eyeHeight_ = core.mem_r16s(core.mem_r32(player + kObjectClass) + kClassEyeHeight);
  const bool crouched = (core.mem_r32(core.mem_r32(player + kObjectActor) + kActorFlags) & kActorCrouched) != 0u;
  const auto word = [&core, place](std::uint32_t axis) {
    return static_cast<double>(static_cast<std::int32_t>(core.mem_r32(place + 4u * axis)));
  };
  const double head = word(1) - eyeHeight_ * (crouched ? kCrouched : 1.0);
  // Steps and crouching move the head at once; the camera follows.
  const bool near = placed_ && std::abs(head - pivot_[1]) < 2.0 * eyeHeight_;
  pivot_ = {word(0), near ? std::lerp(pivot_[1], head, kHeadEase) : head, word(2)};
}

Vector3 ShoulderCamera::standOff(Core &core, std::uint32_t player, const Matrix3 &axes) {
  const Vector3 right = column(axes, 0);
  const Vector3 down = column(axes, 1);
  const Vector3 back = along({}, column(axes, 2), -1.0);
  const double margin = kWallMargin * eyeHeight_;
  const auto framed = [this](double Framing::*part) {
    return std::lerp(kFree.*part, kAiming.*part, aimShare_) * eyeHeight_;
  };
  const Vector3 head = along(pivot_, {0.0, -1.0, 0.0}, framed(&Framing::rise));
  const double side = clearance(core, player, head, right, framed(&Framing::side), margin);
  side_ = placed_ ? toward(side_, side) : side;
  const Vector3 shoulder = along(head, right, side_);
  // The eye and the corners of what is right before it.
  double free = framed(&Framing::back);
  for (const double across : {-1.0, 1.0}) {
    for (const double over : {-1.0, 1.0}) {
      const Vector3 corner = along(along(shoulder, right, across * margin * 0.8), down, over * margin * 0.6);
      free = std::min(free, clearance(core, player, corner, back, free, margin));
    }
  }
  // And the head stays in sight past a post.
  const Vector3 behind = along(shoulder, back, free);
  if (const double sight = distanceBetween(pivot_, behind); sight > 0.0) {
    const Vector3 line = along({}, {behind[0] - pivot_[0], behind[1] - pivot_[1], behind[2] - pivot_[2]}, 1.0 / sight);
    free *= clearance(core, player, pivot_, line, sight, margin) / sight;
  }
  distance_ = placed_ ? toward(distance_, free) : free;
  return along(shoulder, back, distance_);
}

void ShoulderCamera::place(
    Core &core, std::uint32_t player, std::uint32_t controller, const ViewAngles &view, bool aiming) {
  followHead(core, player);
  aimShare_ += ((aiming ? 1.0 : 0.0) - aimShare_) * kAimEase;
  const Matrix3 axes = viewAxes(view);
  Vector3 exact = standOff(core, player, axes);
  placed_ = true;
  if (arrival_ > 0) {
    --arrival_;
    const double left = static_cast<double>(arrival_) / kArrivalTicks;
    const double share = left * left * (3.0 - 2.0 * left);
    for (std::uint32_t axis = 0; axis < exact.size(); ++axis) {
      exact[axis] = std::lerp(exact[axis], core.mem_r16s(controller + kCameraControllerPosition + 2u * axis), share);
    }
  }
  setHidden(core, player, distanceBetween(exact, pivot_) < (hidden_ ? kShowBeyond : kHideWithin) * eyeHeight_);
  eye_ = steadiestPlace(axes, pivot_, exact);
  const std::uint32_t source = core.mem_r32(core.mem_r32(kCameraPointerAddress) + kCameraSourceTransform);
  writeView(core, source, view);
  for (std::uint32_t axis = 0; axis < eye_.size(); ++axis) {
    const auto whole = static_cast<std::int32_t>(std::lround(eye_[axis] + shake_[axis]));
    core.mem_w32(source + kMatrixTranslation + 4u * axis, static_cast<std::uint32_t>(whole));
  }
  shake_ = {};
}

void ShoulderCamera::setHidden(Core &core, std::uint32_t player, bool hidden) {
  if (hidden == hidden_) {
    return;
  }
  hidden_ = hidden;
  for (const std::uint32_t object : {player, core.mem_r32(player + kObjectHeld)}) {
    const std::uint32_t slot = object != 0u ? core.mem_r32(object + kObjectSkeleton) : 0u;
    if (slot != 0u) {
      const std::uint32_t flags = core.mem_r32(slot) + kSkeletonFlags;
      core.mem_w32(flags, hidden ? core.mem_r32(flags) | kSkeletonHidden : core.mem_r32(flags) & ~kSkeletonHidden);
    }
  }
}

void ShoulderCamera::show(Core &core, std::uint32_t player) {
  setHidden(core, player, false);
}

} // namespace c12
