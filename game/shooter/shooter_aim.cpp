#include "shooter/shooter_aim.h"

#include "core.h"
#include "facts/title_facts.h"
#include "guest_call.h"
#include "shooter/guest_trace.h"
#include "shooter/shoulder_camera.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <optional>

namespace c12 {
namespace {

using lucent::rotation::Vector3;

constexpr const char *kOwner = "C-12 shooter aim";
// The guest's rays are signed half words long.
constexpr double kShotReach = 8000.0;
constexpr double kWorldEdge = 32000.0;
// In his eye heights: where the ray starts past him, the nearest his torso turns to, and the nearest his weapon does.
constexpr double kPastHim = 0.12;
constexpr double kTorsoReach = 2.0;
constexpr double kWeaponReach = 0.5;

double dot(const Vector3 &a, const Vector3 &b) {
  return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

Vector3 minus(const Vector3 &a, const Vector3 &b) {
  return {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
}

Vector3 along(const Vector3 &from, const Vector3 &direction, double length) {
  return {from[0] + direction[0] * length, from[1] + direction[1] * length, from[2] + direction[2] * length};
}

Vector3 forwardOf(const ViewAngles &view) {
  const auto axes = viewAxes(view);
  return {axes[0][2], axes[1][2], axes[2][2]};
}

// The length of the ray that stays within the guest's coordinates.
double within(const Vector3 &from, const Vector3 &direction) {
  double length = kShotReach;
  for (std::size_t axis = 0; axis < from.size(); ++axis) {
    if (direction[axis] != 0.0) {
      length = std::min(length, (std::copysign(kWorldEdge, direction[axis]) - from[axis]) / direction[axis]);
    }
  }
  return std::max(length, 1.0);
}

bool isEnemy(Core &core, std::uint32_t object) {
  return object != 0u && (core.mem_r8(object + kObjectTargetKind) & kTargetable) != 0u &&
         static_cast<std::int8_t>(core.mem_r8(object + kObjectTargetSide)) >= 0 &&
         core.mem_r16s(object + kObjectHealth) > 0;
}

Vector3 centreOf(Core &core, std::uint32_t object) {
  return {static_cast<double>(core.mem_r16s(object + kObjectCentre)),
          static_cast<double>(core.mem_r16s(object + kObjectCentre + 2u)),
          static_cast<double>(core.mem_r16s(object + kObjectCentre + 4u))};
}

// The weapon in hand is a gun, not the blade.
bool holdsGun(Core &core) {
  const std::uint32_t kind = core.mem_r32(kCurrentWeaponAddress);
  return kind != kWeaponBlade && kind < kWeapons;
}

// He runs without firing: a running arm carries the gun, and it comes up to fire.
bool carriesGun(Core &core, std::uint32_t player) {
  const std::uint32_t trigger = core.mem_r32(core.mem_r32(kControlTableAddress) + kControlFireAction);
  const std::uint32_t actor = core.mem_r32(player + kObjectActor);
  return (core.mem_r32(actor + kActorActions) & kActionRun) != 0u && core.mem_r16(actor + kActorAimTicks) == 0u &&
         (core.mem_r16(trigger + kButtonFlags) & kButtonDown) == 0u;
}

void writeHalves(Core &core, std::uint32_t address, const Vector3 &point) {
  for (std::uint32_t axis = 0; axis < point.size(); ++axis) {
    const double whole = std::clamp(std::round(point[axis]), -32768.0, 32767.0);
    core.mem_w16(address + 2u * axis, static_cast<std::uint16_t>(static_cast<std::int16_t>(whole)));
  }
}

} // namespace

void ShooterAim::rest() {
  *this = {};
}

void ShooterAim::look(Core &core, std::uint32_t player, const ShoulderCamera &camera, const ViewAngles &view) {
  const Vector3 forward = forwardOf(view);
  eye_ = camera.eye();
  height_ = camera.eyeHeight();
  const double level = std::max(dot(minus(camera.pivot(), eye_), forward), 0.0) + kPastHim * height_;
  start_ = level;
  const Vector3 from = along(eye_, forward, level);
  double length = within(from, forward);
  enemy_ = 0;
  if (const auto wall = traceWorld(core, from, along(from, forward, length), 0u, kShotRequires, false, player)) {
    length = std::clamp(dot(minus(wall->point, from), forward), 1.0, length);
  }
  if (const auto thing = traceObjects(core, from, along(from, forward, length), player)) {
    length = std::clamp(dot(minus(thing->point, from), forward), 1.0, length);
    enemy_ = isEnemy(core, thing->object) ? thing->object : 0u;
  }
  // A wall beside him may be in front of the ray's start: what lies behind it is not in view.
  if (enemy_ != 0u && traceWorld(core, eye_, from, 0u, kShotRequires, false, player)) {
    enemy_ = 0u;
  }
  point_ = along(from, forward, length);
  reach_ = level + std::max(length, kTorsoReach * height_);
}

void ShooterAim::target(Core &core, std::uint32_t targeting, const ViewAngles &view) const {
  const std::uint32_t before = core.mem_r32(targeting + kTargetingFound);
  std::uint16_t flags = core.mem_r16(targeting + kTargetingFlags) & kTargetingKept;
  // The view may have turned since the crosshair's ray: the torso follows it now.
  writeHalves(core, targeting + kTargetingAimPoint, along(eye_, forwardOf(view), reach_));
  flags |= kTargetingHasPoint;
  const std::uint32_t enemy = isEnemy(core, enemy_) ? enemy_ : 0u;
  if (enemy != 0u) {
    flags |= kTargetingInFront;
    writeHalves(core, targeting + kTargetingMarker, centreOf(core, enemy));
    if (enemy != before) {
      core.mem_w16(targeting + kTargetingMarkerTicks, kMarkerTicks);
      core.mem_w16(targeting + kTargetingHealthTicks, 0u);
      core.mem_w32(targeting + kTargetingShownHealth, core.mem_r16(enemy + kObjectHealth));
    } else if (const std::uint16_t left = core.mem_r16(targeting + kTargetingMarkerTicks); left != 0u) {
      core.mem_w16(targeting + kTargetingMarkerTicks, left - 1u);
    }
  }
  core.mem_w16(targeting + kTargetingFlags, flags);
  core.mem_w32(targeting + kTargetingFound, enemy);
  core.mem_w32(targeting + kTargetingHasTarget, enemy != 0u ? 1u : 0u);
  core.mem_w32(targeting + kTargetingLocked, 0u);
  // The weapon stays raised.
  core.mem_w32(targeting + kTargetingActive, 1u);
}

void ShooterAim::release(Core &core, std::uint32_t player) {
  const std::uint32_t targeting = core.mem_r32(player + kObjectState) + kPlayerTargeting;
  core.mem_w16(targeting + kTargetingFlags, core.mem_r16(targeting + kTargetingFlags) & kTargetingKept);
  for (const std::uint32_t word : {kTargetingFound, kTargetingHasTarget, kTargetingLocked, kTargetingActive}) {
    core.mem_w32(targeting + word, 0u);
  }
}

void ShooterAim::raiseWeapon(Core &core, std::uint32_t player, std::uint32_t entries, std::uint32_t count) {
  if (!holdsGun(core) || carriesGun(core, player)) {
    return;
  }
  constexpr std::array<std::array<std::uint16_t, 2>, 4> kRaised{{{kGunLowTargeting, kGunRaisedTargeting},
                                                                 {kGunLow, kGunRaised},
                                                                 {kGunFiresLow, kGunFires},
                                                                 {kGunFiresSecondLow, kGunFiresSecond}}};
  for (std::uint32_t entry = entries; entry != entries + count * kAnimationEntryBytes; entry += kAnimationEntryBytes) {
    for (const auto &[low, raised] : kRaised) {
      if (core.mem_r16(entry) == low) {
        core.mem_w16(entry, raised);
        core.mem_w32(entry + kAnimationSpeed, 0u); // its own pace, not the legs'
        break;
      }
    }
  }
}

void ShooterAim::turnWeapon(Core &core, std::uint32_t player) const {
  const std::uint32_t weapon = core.mem_r32(player + kObjectHeld);
  if (weapon == 0u || !holdsGun(core) || height_ == 0.0 || carriesGun(core, player)) {
    return;
  }
  const std::uint32_t matrix = weapon + kObjectTransform;
  Vector3 hand{};
  for (std::uint32_t axis = 0; axis < hand.size(); ++axis) {
    hand[axis] = static_cast<std::int32_t>(core.mem_r32(matrix + kMatrixTranslation + 4u * axis));
  }
  // Against a wall the point is beside or behind the weapon, which then keeps to the ray.
  const Vector3 ray = minus(point_, eye_);
  const double length = std::sqrt(dot(ray, ray));
  if (length == 0.0) {
    return;
  }
  const Vector3 forward = along({}, ray, 1.0 / length);
  const double nearer = kWeaponReach * height_ - dot(minus(point_, hand), forward);
  Vector3 at = nearer > 0.0 ? along(point_, forward, nearer) : point_;
  // Its shot leaves the muzzle beside the hand, so that line meets the point; the visor aims it the same way.
  const std::uint32_t muzzle = core.mem_r32(weapon + kObjectState) + kWeaponMuzzle;
  const auto axes = viewAxes({.yaw = std::atan2(forward[0], forward[2]) / kRadiansPerUnit,
                              .pitch = std::asin(std::clamp(-forward[1], -1.0, 1.0)) / kRadiansPerUnit});
  for (std::size_t axis = 0; axis < at.size(); ++axis) {
    at[axis] -= axes[axis][0] * core.mem_r16s(muzzle) + axes[axis][1] * core.mem_r16s(muzzle + 2u);
  }

  GuestCalls calls(core, 24u);
  const std::uint32_t scratch = calls.scratch();
  constexpr Vector3 kDown{0.0, 4096.0, 0.0}; // the visor hands over its view's down the same way
  for (std::uint32_t axis = 0; axis < at.size(); ++axis) {
    core.mem_w32(scratch + 4u * axis, static_cast<std::uint32_t>(static_cast<std::int32_t>(std::lround(at[axis]))));
    core.mem_w32(scratch + 12u + 4u * axis, static_cast<std::uint32_t>(static_cast<std::int32_t>(kDown[axis])));
  }
  psx::cpu::callGuestNow(core, kOwner, kMatrixLookAtAddress, matrix, scratch, scratch + 12u);
  // The model is drawn from its first joint's matrix.
  if (const std::uint32_t slot = core.mem_r32(weapon + kObjectSkeleton); slot != 0u) {
    const std::uint32_t joint = core.mem_r32(core.mem_r32(slot) + kSkeletonJoints) + kJointMatrix;
    for (std::uint32_t half = 0; half < 9u; ++half) {
      core.mem_w16(joint + 2u * half, core.mem_r16(matrix + 2u * half));
    }
  }
}

} // namespace c12
