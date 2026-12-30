#include "camera/visor_aim.h"

#include "camera/view_matrix.h"
#include "core.h"
#include "facts/title_facts.h"
#include "game.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "render/camera_depth.h"
#include "runtime/session.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace c12 {
namespace {

constexpr const char *kOwner = "C-12 visor aim";

// Past a worn stick's rest position.
constexpr double kDeadZone = 0.12;
constexpr double kStickReach = 127.0;
// Half the angle of retail's farthest crosshair, 102 and 29 pixels off the centre at the visor's 380 projection, and
// the most a rate grows in a tick.
constexpr double kYawTopRate = 86.0;
constexpr double kPitchTopRate = 25.0;
constexpr double kStickStep = 22.0;
// A held direction reaches the top rate over this many ticks, so a tap is a small turn.
constexpr double kPadTicksToTop = 14.0;
constexpr double kOne = 4096.0;
// The mouse turns the view by its distance, in the same angle steps as the follow camera.
constexpr double kMouseUnitsPerCount = 1.0;
// The right stick on a mounted gun, pushed fully, in units a tick: across as retail's left stick; retail's 9 up and
// down take seconds for the gun's height.
constexpr double kGunYawTopRate = 48.0;
constexpr double kGunPitchTopRate = 24.0;

struct Deflection {
  double x = 0.0;
  double y = 0.0;
};

std::uint32_t padState(Core &core) {
  return core.mem_r16(kPadPortAddress) * kPadStateStride;
}

// The stick's direction with its reach past the dead zone squared.
Deflection leftStick(Core &core) {
  if ((core.mem_r16(kPadModeAddress) & kPadModeAnalog) == 0u) {
    return {};
  }
  const std::uint32_t sticks = kPadSticksAddress + padState(core);
  const double x = (core.mem_r8(sticks) - 128.0) / kStickReach;
  const double y = (core.mem_r8(sticks + 1u) - 128.0) / kStickReach;
  const double reach = std::hypot(x, y);
  if (reach <= kDeadZone) {
    return {};
  }
  const double past = std::min((reach - kDeadZone) / (1.0 - kDeadZone), 1.0);
  const double speed = past * past / reach;
  return {x * speed, y * speed};
}

// Whether a direction is held and free for the visor, which then takes it.
bool takeDirection(Core &core, std::uint32_t action) {
  const std::uint32_t taken = core.mem_r32(action + kButtonTaken);
  if ((taken != 0u && taken != kButtonTakenByVisor) || (core.mem_r16(action + kButtonFlags) & kButtonDown) == 0u) {
    return false;
  }
  core.mem_w32(action + kButtonTaken, kButtonTakenByVisor);
  return true;
}

// Opposite directions leave the axis alone.
double padAxis(Core &core, std::uint32_t negative, std::uint32_t positive) {
  const bool back = takeDirection(core, negative);
  const bool on = takeDirection(core, positive);
  return (on ? 1.0 : 0.0) - (back ? 1.0 : 0.0);
}

std::int16_t fixed(double value) {
  return static_cast<std::int16_t>(std::lround(value * kOne));
}

void runGuestUpdate(Core &core) {
  psx::cpu::callOriginalToReturn(core, kVisorAimUpdateAddress, psx::cpu::ExecutionBudget::currentTurn(core), kOwner);
}

// The crosshair stands where retail's would for the rate: twice it off the centre.
double crosshairOffset(double rate, double projection) {
  return std::tan(rate * 2.0 * kRadiansPerUnit) * projection;
}

} // namespace

void VisorAim::Axis::adopt(std::int32_t guestAngle, std::int32_t guestRate) {
  if (whole() != guestAngle) {
    angle = guestAngle;
    rate = guestRate;
  }
}

void VisorAim::Axis::turn(double wanted, double step) {
  // A rate grows in steps and falls at once, as retail's; let go, it halves.
  if (wanted == 0.0) {
    rate = std::abs(rate) < 0.5 ? 0.0 : rate / 2.0;
  } else {
    rate = std::clamp(wanted, std::min(rate, 0.0) - step, std::max(rate, 0.0) + step);
  }
  angle += rate;
}

std::int32_t VisorAim::Axis::whole() const {
  return static_cast<std::int16_t>(std::lround(angle));
}

void VisorAim::registerOverrides(Game &game) {
  psx::cpu::installNativeOverride(game.core, kVisorAimUpdateAddress, "c12::VisorAim", updateOverride);
}

bool VisorAim::ownsTick(Core &core) {
  if (core.mem_r16(kVisorModeAddress) != kVisorModeWorn) {
    return false;
  }
  const std::uint32_t button = core.mem_r32(core.mem_r32(kControlTableAddress) + kControlVisorAction);
  const std::uint32_t taken = core.mem_r32(button + kButtonTaken);
  return (taken == 0u || taken == kButtonTakenByVisor) && (core.mem_r16(button + kButtonFlags) & kButtonDown) != 0u;
}

void VisorAim::updateOverride(Core *host) {
  Core &core = *host;
  const std::uint32_t link = core.r[31];
  shooterMode(core).handToVisor(core);
  if (ownsTick(core)) {
    visorAim(core).update(core);
  } else {
    // The guest takes its angles from the camera's range as a signed half word.
    const RetailDepthRange range(core);
    if (core.mem_r16(kVisorModeAddress) == kVisorModeGun) {
      visorAim(core).updateGun(core);
    } else {
      runGuestUpdate(core);
    }
  }
  core.r[31] = link;
}

void VisorAim::updateGun(Core &core) {
  const std::uint32_t gun = core.mem_r32(core.mem_r32(kVisorPlayerAddress) + kObjectState);
  const psx::input::CameraLook stick = core.game->pad.cameraStick();
  const psx::input::MouseMotion mouse = core.game->pad.mouseLook();
  const std::uint16_t zoom = core.mem_r16(gun + kGunZoom);
  // Squared for fine aiming, and slower the closer the gun looks.
  const double push = std::hypot(stick.x, stick.y) * zoom / kGunNoZoom;
  // Turns one angle and returns what the guest will find there.
  const auto turned = [&core](Axis &axis, std::uint32_t word, double by, std::uint32_t least, std::uint32_t most) {
    const std::int32_t before = core.mem_r16s(word);
    axis.adopt(before, 0);
    if (by != 0.0) {
      axis.angle = std::clamp(
          axis.angle + by, static_cast<double>(core.mem_r16s(least)), static_cast<double>(core.mem_r16s(most)));
      core.mem_w16(word, static_cast<std::uint16_t>(axis.whole()));
    }
    return axis.whole() - before;
  };
  const std::int32_t yawBy = turned(yaw_,
                                    kVisorYawAddress,
                                    stick.x * push * kGunYawTopRate + mouse.x * kMouseUnitsPerCount,
                                    gun + kGunYawLeast,
                                    gun + kGunYawMost);
  const std::int32_t pitchBy = turned(pitch_,
                                      kVisorPitchAddress,
                                      stick.y * push * kGunPitchTopRate - mouse.y * kMouseUnitsPerCount,
                                      gun + kGunPitchLeast,
                                      gun + kGunPitchMost);
  const std::uint32_t motor = core.mem_r32(gun + kGunMotor);
  const std::uint32_t motorStep = core.mem_r32(gun + kGunMotorStep);
  runGuestUpdate(core);
  // The guest runs the motor up only for a turn or a zoom of its own; otherwise it has just stopped it.
  if ((yawBy != 0 || pitchBy != 0) && core.mem_r32(gun + kGunMotorStep) == 0u) {
    const std::uint32_t step = motorStep + kGunMotorStepTurning;
    core.mem_w32(gun + kGunMotorStep, step);
    core.mem_w32(gun + kGunMotor, std::min(motor + step, kGunMotorMost));
  }
}

void VisorAim::update(Core &core) {
  core.mem_w32(core.mem_r32(core.mem_r32(kControlTableAddress) + kControlVisorAction) + kButtonTaken,
               kButtonTakenByVisor);
  yaw_.adopt(static_cast<std::int16_t>(core.mem_r16(kVisorYawAddress)),
             static_cast<std::int32_t>(core.mem_r32(kVisorYawRateAddress)));
  pitch_.adopt(static_cast<std::int16_t>(core.mem_r16(kVisorPitchAddress)),
               static_cast<std::int32_t>(core.mem_r32(kVisorPitchRateAddress)));
  const Deflection stick = leftStick(core);
  const Deflection pad{padAxis(core, kAimLeftActionAddress, kAimRightActionAddress),
                       padAxis(core, kAimUpActionAddress, kAimDownActionAddress)};
  if (stick.x == 0.0 && stick.y == 0.0 && (pad.x != 0.0 || pad.y != 0.0)) {
    yaw_.turn(pad.x * kYawTopRate, kYawTopRate / kPadTicksToTop);
    pitch_.turn(pad.y * kPitchTopRate, kPitchTopRate / kPadTicksToTop);
  } else {
    yaw_.turn(stick.x * kYawTopRate, kStickStep);
    pitch_.turn(stick.y * kPitchTopRate, kStickStep);
  }
  const psx::input::MouseMotion mouse = core.game->pad.mouseLook();
  yaw_.angle += mouse.x * kMouseUnitsPerCount;
  // The visor pitches as a flight stick does; mouse up looks up.
  pitch_.angle -= mouse.y * kMouseUnitsPerCount;
  pitch_.angle = std::clamp(pitch_.angle, -kVisorPitchLimit, kVisorPitchLimit);
  core.mem_w16(kVisorYawAddress, static_cast<std::uint16_t>(yaw_.whole()));
  core.mem_w16(kVisorPitchAddress, static_cast<std::uint16_t>(pitch_.whole()));
  core.mem_w32(kVisorYawRateAddress, static_cast<std::uint32_t>(std::lround(yaw_.rate)));
  core.mem_w32(kVisorPitchRateAddress, static_cast<std::uint32_t>(std::lround(pitch_.rate)));
  core.mem_w32(kVisorCrosshairSpeedAddress, 0u);

  const std::uint32_t camera = core.mem_r32(kCameraPointerAddress);
  const double projection = core.mem_r16(camera + kCameraProjection);
  // The pitch opposes the crosshair's rows.
  const double x = crosshairOffset(yaw_.rate, projection);
  const double y = -crosshairOffset(pitch_.rate, projection);
  core.mem_w16(kVisorCrosshairAddress, static_cast<std::uint16_t>(kVisorCentreX + std::lround(x)));
  core.mem_w16(kVisorCrosshairAddress + 2u, static_cast<std::uint16_t>(kVisorCentreY + std::lround(y)));
  const double length = std::sqrt(x * x + y * y + projection * projection);
  const std::array<double, 3> direction{x / length, y / length, projection / length};
  for (std::uint32_t i = 0; i < direction.size(); ++i) {
    core.mem_w16(kVisorDirectionAddress + i * 2u, static_cast<std::uint16_t>(fixed(direction[i])));
  }

  const std::uint32_t player = core.mem_r32(kVisorPlayerAddress);
  const std::uint32_t body = core.mem_r32(player + kObjectBody);
  core.mem_w16(body + kBodyYaw, static_cast<std::uint16_t>(yaw_.whole()));
  core.mem_w32(body, core.mem_r32(body) | kBodyTurned);

  const std::uint32_t view = core.mem_r32(camera + kCameraSourceTransform);
  writeView(core, view, {.yaw = yaw_.angle, .pitch = pitch_.angle});
  core.mem_w32(view + kMatrixTranslation, core.mem_r32(player + kObjectTransform + kMatrixTranslation));
  core.mem_w32(view + kMatrixTranslation + 8u, core.mem_r32(player + kObjectTransform + kMatrixTranslation + 8u));
  std::int32_t eye = static_cast<std::int16_t>(core.mem_r16(core.mem_r32(player + kObjectClass) + kClassEyeHeight));
  if ((core.mem_r32(core.mem_r32(player + kObjectActor) + kActorFlags) & kActorCrouched) != 0u) {
    eye /= 3;
  }
  const auto height = static_cast<std::int32_t>(core.mem_r32(view + kMatrixTranslation + 4u));
  const std::int32_t wanted =
      static_cast<std::int32_t>(core.mem_r32(player + kObjectTransform + kMatrixTranslation + 4u)) - eye;
  core.mem_w32(view + kMatrixTranslation + 4u, static_cast<std::uint32_t>(height + ((wanted - height) >> 2)));

  const std::uint32_t hum = core.mem_r32(kVisorSoundAddress);
  if (hum != kNoSound) {
    psx::cpu::callGuestNow(core, kOwner, kVisorSoundUpdateAddress, hum, 0u, 1u);
  }
  psx::cpu::callGuestNow(core, kOwner, kVisorTickEndAddress);
}

} // namespace c12
