#include "shooter/shooter_mode.h"

#include "core.h"
#include "facts/title_facts.h"
#include "game.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "replay/camera_motion.h"
#include "runtime/session.h"
#include "shooter/guest_trace.h"
#include "shooter/target_marks.h"
#include "title/enhancements.h"

#include <lucent/log.h>

#include <algorithm>
#include <cmath>

namespace c12 {
namespace {

constexpr const char *kOwner = "C-12 shooter mode";
constexpr std::uint32_t kArgument0 = 4;
constexpr std::uint32_t kArgument1 = 5;
constexpr std::uint32_t kResult = 2;
constexpr std::uint32_t kReturnAddress = 31;

constexpr double kPitchLimit = 0x2E0;
// The follow camera looks down at him; the crosshair wants the view nearly level.
constexpr double kPitchAtStart = -0x48;
constexpr double kLevelling = 0.25;
constexpr int kFixedAfter = 2; // ticks without the stick's turn: a zone fixes the angles
constexpr int kReturnTicks = 10;
// How far from the crosshair's point the light may end: in eye heights, and per unit of distance from the camera.
constexpr double kSpotNear = 0.2;
constexpr double kSpotNearFar = 0.02;

std::uint16_t angle(double value) {
  return static_cast<std::uint16_t>(static_cast<std::uint32_t>(std::lround(value)) & kAngleMask);
}

std::uint32_t player(Core &core) {
  return core.mem_r32(kPlayerPointerAddress);
}

std::uint32_t viewSource(Core &core) {
  return core.mem_r32(core.mem_r32(kCameraPointerAddress) + kCameraSourceTransform);
}

void original(Core &core, std::uint32_t address) {
  psx::cpu::callOriginalToReturn(core, address, psx::cpu::ExecutionBudget::currentTurn(core), kOwner);
}

} // namespace

void ShooterMode::registerOverrides(Game &game) {
  const auto install = [&game](std::uint32_t address, void (*body)(Core *)) {
    psx::cpu::installNativeOverride(game.core, address, "c12::ShooterMode", body);
  };
  install(kPlayerMoveAddress, playerMoveOverride);
  install(kTargetingUpdateAddress, targetingOverride);
  install(kTargetingTargetAddress, targetOverride);
  install(kWeaponPlaceAddress, weaponPlaceOverride);
  install(kWeaponFireBeamAddress, fireBeamOverride);
  install(kWeaponFireSalvoAddress, fireSalvoOverride);
  install(kCameraShakeAddress, cameraShakeOverride);
  install(kViewCollectCellsAddress, collectCellsOverride);
  install(kHudDrawAddress, hudDrawOverride);
  install(kTargetingDrawAddress, targetingDrawOverride);
  install(kFindPushAddress, findHoldOverride<kFindPushAddress>);
  install(kFindClimbAddress, findHoldOverride<kFindClimbAddress>);
  install(kUpdateSightAddress, updateSightOverride);
  install(kSelectAnimationAddress, selectAnimationOverride);
}

std::optional<lucent::rotation::Vector3> ShooterMode::pivot() const {
  return owns_ ? std::optional(camera_.pivot()) : std::nullopt;
}

bool ShooterMode::playable(Core &core) {
  const std::uint32_t object = player(core);
  if (object == 0u || core.mem_r32(kSceneStateAddress) != kSceneStateRunning ||
      core.mem_r32(kActiveCinemaAddress) != 0u || core.mem_r16(kVisorModeAddress) != 0u ||
      static_cast<std::int8_t>(core.mem_r8(object + kObjectTargetSide)) < 0) {
    return false;
  }
  if (follower(core) == 0u) {
    return false;
  }
  constexpr std::uint32_t kOffHisFeet = kActorClimbing | kActorPushing | kActorInVisor;
  return (core.mem_r32(core.mem_r32(object + kObjectActor) + kActorFlags) & kOffHisFeet) == 0u;
}

std::uint32_t ShooterMode::follower(Core &core) {
  const std::uint32_t controller = core.mem_r32(kCameraRigAddress + kRigController);
  return controller != 0u && (core.mem_r32(controller + kCameraAttributes) & kCameraActive) != 0u &&
                 core.mem_r32(controller + kCameraFollows) == player(core) + kObjectTransform
             ? controller
             : 0u;
}

void ShooterMode::takeFromGuest(Core &core) {
  const ViewAngles guest = readView(core, viewSource(core));
  if (fixedTicks_ < kFixedAfter) {
    take(core, guest, true);
    return;
  }
  // A zone's camera may look at him from anywhere: the view starts behind him.
  const std::uint32_t body = core.mem_r32(player(core) + kObjectBody);
  take(core, {.yaw = static_cast<double>(core.mem_r16s(body + kBodyYaw)), .pitch = kPitchAtStart}, false);
  CameraMotion::cutView(core);
}

void ShooterMode::afterScan(Core &core) {
  if (!shooterModeOn()) {
    if (owns_) {
      leave(core, true);
    }
    visorKey_.rest();
    inVisor_ = false;
    return;
  }
  if (core.mem_r32(kSceneStateAddress) != kSceneStateRunning || core.mem_r32(kGameModeAddress) != 0u) {
    return;
  }
  aiming_ = visorKey_.takeAim(core);
  fixedTicks_ = std::min(fixedTicks_ + 1, kFixedAfter); // until the stick is asked for again this tick
  if (inVisor_ && core.mem_r16(kVisorModeAddress) != kVisorModeWorn && !playable(core)) {
    inVisor_ = false;
  }
  const bool wanted = playable(core);
  if (owns_ && !wanted) {
    leave(core, core.mem_r32(kActiveCinemaAddress) == 0u);
  } else if (!owns_ && wanted && !inVisor_) {
    takeFromGuest(core);
  }
  if (!owns_) {
    steerPush(core);
    return;
  }
  const ViewAngles turn = look_.turn(core, {.aiming = camera_.aimShare(), .onTarget = aim_.enemy() != 0u});
  view_.yaw = std::remainder(view_.yaw + turn.yaw, kUnitsPerTurn);
  levelling_ = levelling_ && turn.pitch == 0.0 && std::abs(view_.pitch - kPitchAtStart) > 1.0;
  const double level = levelling_ ? (kPitchAtStart - view_.pitch) * kLevelling : 0.0;
  view_.pitch = std::clamp(view_.pitch + turn.pitch + level, -kPitchLimit, kPitchLimit);
  core.mem_w32(kMoveYawAddress, angle(view_.yaw));
}

// The guest's camera may stand beside him while he holds a crate, and its push goes by his own heading: forward pushes
// and back pulls, as over the shoulder.
void ShooterMode::steerPush(Core &core) {
  const std::uint32_t object = player(core);
  if (object != 0u && (core.mem_r32(core.mem_r32(object + kObjectActor) + kActorFlags) & kActorPushing) != 0u) {
    core.mem_w32(kMoveYawAddress, core.mem_r16(core.mem_r32(object + kObjectBody) + kBodyYaw) & kAngleMask);
  }
}

void ShooterMode::take(Core &core, const ViewAngles &view, bool eased) {
  lucent::debug("c12.shooter", "takes the view, yaw {:.0f} pitch {:.0f}", view.yaw, view.pitch);
  const std::uint32_t object = player(core);
  // A lock-on held when the mode came on has the guest's camera.
  psx::cpu::callGuestNow(core, kOwner, kCameraLeaveLockOnAddress);
  core.mem_w8(object + kObjectBlendAnimation, kBlendWholeBody);
  view_ = {.yaw = view.yaw, .pitch = std::clamp(view.pitch, -kPitchLimit, kPitchLimit)};
  camera_.forget();
  camera_.arrive(eased);
  aim_.rest();
  walk_.rest();
  look_.rest();
  levelling_ = eased;
  owns_ = true;
  inVisor_ = false;
  returning_ = 0;
}

void ShooterMode::leave(Core &core, bool eased) {
  lucent::debug("c12.shooter", "lets the view go");
  owns_ = false;
  nearFade_.clear(core);
  // A zone's fixed camera may stand anywhere, too far to turn back to.
  const bool fixed = fixedTicks_ >= kFixedAfter;
  returning_ = eased && !fixed ? kReturnTicks : 0;
  if (eased && fixed) {
    CameraMotion::cutView(core);
  }
  if (const std::uint32_t object = player(core);
      object != 0u && core.mem_r32(kSceneStateAddress) == kSceneStateRunning) {
    ShooterAim::release(core, object);
    core.mem_w8(object + kObjectBlendAnimation, kBlendWholeBody);
  }
}

bool ShooterMode::leadCamera(Core &core, std::uint32_t controller) {
  if (!shooterModeOn()) {
    return false;
  }
  fixedTicks_ = 0;
  if (!owns_) {
    return false;
  }
  core.mem_w16(controller + kCameraManualYaw, angle(view_.yaw));
  core.mem_w16(controller + kCameraManualPitch, angle(view_.pitch));
  core.mem_w32(controller + kCameraControllerFlags,
               (core.mem_r32(controller + kCameraControllerFlags) | kCameraFlagManualYaw | kCameraFlagManualPitch) &
                   ~kCameraFlagSettled);
  return true;
}

void ShooterMode::handToVisor(Core &core) {
  if (!owns_ || core.mem_r16(kVisorModeAddress) == 0u) {
    return;
  }
  const bool worn = core.mem_r16(kVisorModeAddress) == kVisorModeWorn;
  leave(core, false);
  if (!worn) {
    return;
  }
  inVisor_ = true;
  core.mem_w16(kVisorYawAddress, angle(view_.yaw));
  core.mem_w16(kVisorPitchAddress,
               static_cast<std::uint16_t>(static_cast<std::int16_t>(
                   std::lround(std::clamp(view_.pitch, -kVisorPitchLimit, kVisorPitchLimit)))));
}

bool ShooterMode::lookAt(const lucent::rotation::Vector3 &point) {
  const lucent::rotation::Vector3 &eye = camera_.eye();
  const double x = point[0] - eye[0];
  const double y = point[1] - eye[1];
  const double z = point[2] - eye[2];
  view_.yaw = std::atan2(x, z) / kRadiansPerUnit;
  view_.pitch = std::clamp(std::atan2(-y, std::hypot(x, z)) / kRadiansPerUnit, -kPitchLimit, kPitchLimit);
  levelling_ = false;
  return owns_;
}

void ShooterMode::placeView(Core &core) {
  if (inVisor_ && core.mem_r16(kVisorModeAddress) == 0u && playable(core)) {
    // The visor came down in this tick: straight back over the shoulder, looking where it looked.
    take(core,
         {.yaw = static_cast<double>(core.mem_r16s(kVisorYawAddress)),
          .pitch = static_cast<double>(core.mem_r16s(kVisorPitchAddress))},
         false);
    CameraMotion::cutView(core);
  }
  if (owns_ && !playable(core)) {
    leave(core, core.mem_r32(kActiveCinemaAddress) == 0u);
  }
  if (!owns_) {
    easeBack(core);
    return;
  }
  const std::uint32_t object = player(core);
  camera_.place(core, object, follower(core), view_, aiming_);
  core.mem_w16(kCameraRigAddress + kRigYaw, angle(view_.yaw));
  aim_.look(core, object, camera_, view_);
  nearFade_.update(core, object, camera_.eye(), camera_.pivot(), camera_.eyeHeight());
  placeSight(core);
}

// The light from his implant ends where the crosshair is, which the tick knows only now.
void ShooterMode::placeSight(Core &core) {
  if (!sightDue_) {
    return;
  }
  sightDue_ = false;
  const std::uint32_t object = player(core);
  const std::uint32_t aimPoint = core.mem_r32(object + kObjectState) + kPlayerTargeting + kTargetingAimPoint;
  for (std::uint32_t axis = 0; axis < 3u; ++axis) {
    core.mem_w16(aimPoint + 2u * axis,
                 static_cast<std::uint16_t>(static_cast<std::int16_t>(std::lround(aim_.point()[axis]))));
  }
  const std::uint32_t current = core.mem_r32(kCurrentObjectAddress);
  core.mem_w32(kCurrentObjectAddress, object);
  owns_ = false; // the guest's own function runs
  psx::cpu::callGuestNow(core, kOwner, kUpdateSightAddress);
  owns_ = true;
  core.mem_w32(kCurrentObjectAddress, current);
  hideStraySpot(core, core.mem_r32(core.mem_r32(object + kObjectState) + kPlayerSightSpot));
}

// Something between his head and the crosshair's point stops the light early: seen from the shoulder its spot would lie
// beside the crosshair.
void ShooterMode::hideStraySpot(Core &core, std::uint32_t spot) const {
  const std::uint32_t place = core.mem_r32(spot + kEffectMatrix) + kMatrixTranslation;
  double off = 0.0;
  double away = 0.0;
  for (std::uint32_t axis = 0; axis < 3u; ++axis) {
    const double point = aim_.point()[axis];
    off = std::hypot(off, static_cast<std::int32_t>(core.mem_r32(place + 4u * axis)) - point);
    away = std::hypot(away, camera_.eye()[axis] - point);
  }
  if (off > kSpotNear * camera_.eyeHeight() + kSpotNearFar * away) {
    core.mem_w32(spot + kEffectFlags, core.mem_r32(spot + kEffectFlags) | kEffectHidden);
  }
}

void ShooterMode::easeBack(Core &core) {
  if (returning_ == 0) {
    return;
  }
  // The guest's camera goes to its own place by itself; only its look-at would turn the view at once.
  --returning_;
  const std::uint32_t source = viewSource(core);
  const ViewAngles there = readView(core, source);
  const double left = static_cast<double>(returning_) / kReturnTicks;
  const double share = left * left * (3.0 - 2.0 * left);
  writeView(core,
            source,
            {.yaw = there.yaw + turnBetween(there.yaw, view_.yaw) * share,
             .pitch = std::lerp(there.pitch, view_.pitch, share)});
}

void ShooterMode::playerMoveOverride(Core *host) {
  Core &core = *host;
  ShooterMode &mode = shooterMode(core);
  if (mode.owns_ && core.r[kArgument0] == player(core)) {
    mode.walk_.move(core, core.r[kArgument0], mode.view_.yaw, mode.aiming_);
  } else {
    original(core, kPlayerMoveAddress);
  }
}

void ShooterMode::targetingOverride(Core *host) {
  Core &core = *host;
  const ShooterMode &mode = shooterMode(core);
  if (!mode.owns_) {
    original(core, kTargetingUpdateAddress);
  } else if (core.mem_r32(kGameModeAddress) == 0u) {
    mode.aim_.target(core, core.r[kArgument0], mode.view_);
  }
}

// Every shot goes along the weapon, which points at the crosshair; only a rocket is still given the enemy there.
void ShooterMode::targetOverride(Core *host) {
  Core &core = *host;
  const ShooterMode &mode = shooterMode(core);
  if (!mode.owns_) {
    original(core, kTargetingTargetAddress);
  } else if (mode.beamTarget_ != 0u) {
    core.r[kResult] = mode.beamTarget_;
  } else {
    core.r[kResult] = core.r[kReturnAddress] == kRocketTargetReturn ? mode.aim_.enemy() : 0u;
  }
}

void ShooterMode::weaponPlaceOverride(Core *host) {
  Core &core = *host;
  original(core, kWeaponPlaceAddress);
  if (const ShooterMode &mode = shooterMode(core); mode.owns_) {
    mode.aim_.turnWeapon(core, player(core));
  }
}

// Without a target the beam goes along Vaughan's body; with one, to the target's centre. The point under the crosshair
// stands in for that centre.
void ShooterMode::fireBeamOverride(Core *host) {
  Core &core = *host;
  ShooterMode &mode = shooterMode(core);
  if (!mode.owns_) {
    original(core, kWeaponFireBeamAddress);
    return;
  }
  const GuestCalls calls(core, kObjectCentre + 8u);
  mode.beamTarget_ = calls.scratch();
  for (std::uint32_t axis = 0; axis < 3u; ++axis) {
    core.mem_w16(mode.beamTarget_ + kObjectCentre + 2u * axis,
                 static_cast<std::uint16_t>(static_cast<std::int16_t>(std::lround(mode.aim_.point()[axis]))));
  }
  original(core, kWeaponFireBeamAddress);
  mode.beamTarget_ = 0u;
}

// The salvo steers after a locked target: here the enemy under the crosshair, or none.
void ShooterMode::fireSalvoOverride(Core *host) {
  Core &core = *host;
  const ShooterMode &mode = shooterMode(core);
  if (!mode.owns_) {
    original(core, kWeaponFireSalvoAddress);
    return;
  }
  const std::uint32_t targeting = core.mem_r32(player(core) + kObjectState) + kPlayerTargeting;
  core.mem_w32(targeting + kTargetingInViewCount, 0u);
  core.mem_w32(targeting + kTargetingLocked, mode.aim_.enemy());
  original(core, kWeaponFireSalvoAddress);
  core.mem_w32(targeting + kTargetingLocked, 0u);
}

void ShooterMode::cameraShakeOverride(Core *host) {
  Core &core = *host;
  const std::uint32_t place = viewSource(core) + kMatrixTranslation;
  const auto read = [&core, place] {
    lucent::rotation::Vector3 at{};
    for (std::uint32_t axis = 0; axis < at.size(); ++axis) {
      at[axis] = static_cast<std::int32_t>(core.mem_r32(place + 4u * axis));
    }
    return at;
  };
  const auto before = read();
  original(core, kCameraShakeAddress);
  if (ShooterMode &mode = shooterMode(core); mode.owns_) {
    const auto after = read();
    mode.camera_.shake({after[0] - before[0], after[1] - before[1], after[2] - before[2]});
  }
}

void ShooterMode::collectCellsOverride(Core *host) {
  Core &core = *host;
  if (core.r[kArgument0] == core.mem_r32(kCameraPointerAddress)) {
    const GuestCalls calls(core);
    shooterMode(core).placeView(core);
  }
  original(core, kViewCollectCellsAddress);
}

void ShooterMode::hudDrawOverride(Core *host) {
  Core &core = *host;
  TargetMarks::show(core, shooterMode(core).owns_);
  original(core, kHudDrawAddress);
}

// The marks at the crosshair stand for the lock-on's.
void ShooterMode::targetingDrawOverride(Core *host) {
  if (!shooterMode(*host).owns_) {
    original(*host, kTargetingDrawAddress);
  }
}

// The guest neither pushes nor climbs while a weapon is aimed, which here it always is.
template <std::uint32_t Address> void ShooterMode::findHoldOverride(Core *host) {
  Core &core = *host;
  if (!shooterMode(core).owns_) {
    original(core, Address);
    return;
  }
  const std::uint32_t active = core.mem_r32(player(core) + kObjectState) + kPlayerTargeting + kTargetingActive;
  const std::uint32_t before = core.mem_r32(active);
  core.mem_w32(active, 0u);
  original(core, Address);
  core.mem_w32(active, before);
}

void ShooterMode::updateSightOverride(Core *host) {
  if (ShooterMode &mode = shooterMode(*host); mode.owns_) {
    mode.sightDue_ = true;
  } else {
    original(*host, kUpdateSightAddress);
  }
}

void ShooterMode::selectAnimationOverride(Core *host) {
  Core &core = *host;
  const std::uint32_t object = core.r[kArgument0];
  const std::uint32_t entries = core.r[kArgument1];
  original(core, kSelectAnimationAddress);
  if (shooterMode(core).owns_ && object == player(core)) {
    ShooterAim::raiseWeapon(core, object, entries, core.r[kResult]);
  }
}

} // namespace c12
