#include "camera/stick_camera.h"

#include "camera_stick.h"
#include "core.h"
#include "execution_control.h"
#include "facts/title_facts.h"
#include "game.h"
#include "native_dispatch.h"
#include "runtime/session.h"
#include "title/enhancements.h"

#include <algorithm>

namespace c12 {

namespace {

constexpr std::uint32_t kArgument0 = 4;
constexpr double kMouseStepsPerCount = 1.0;

// The manual target the stick set this tick, or where the camera stands.
std::int32_t targetOr(Core &core, std::uint32_t target, std::uint32_t angle) {
  const std::uint16_t manual = core.mem_r16(target);
  return manual == kCameraNoTarget ? core.mem_r16(angle) : manual;
}

// Adds the mouse to the tick's manual targets, within the guest's own pitch limits; mouse up looks up and
// mouse right looks right.
void turnByMouse(Core &core, std::uint32_t controller, psx::input::MouseSteps mouse) {
  std::uint32_t manual = 0;
  if (mouse.x != 0) {
    const std::int32_t yaw = targetOr(core, controller + kCameraManualYaw, controller + kCameraOrbitYaw) + mouse.x;
    core.mem_w16(controller + kCameraManualYaw,
                 static_cast<std::uint16_t>(static_cast<std::uint32_t>(yaw) & kAngleMask));
    manual |= kCameraFlagManualYaw;
  }
  if (mouse.y != 0) {
    const std::int32_t pitch = targetOr(core, controller + kCameraManualPitch, controller + kCameraOrbitPitch);
    const auto fromDown =
        static_cast<std::int32_t>(static_cast<std::uint32_t>(pitch + kCameraPitchFromDown) & kAngleMask);
    const std::int32_t turned = std::clamp(fromDown - mouse.y, kCameraPitchLowest, kCameraPitchHighest);
    core.mem_w16(controller + kCameraManualPitch,
                 static_cast<std::uint16_t>(static_cast<std::uint32_t>(turned - kCameraPitchFromDown) & kAngleMask));
    manual |= kCameraFlagManualPitch;
  }
  if (manual != 0) {
    core.mem_w32(controller + kCameraControllerFlags,
                 (core.mem_r32(controller + kCameraControllerFlags) | manual) & ~kCameraFlagSettled);
  }
}

} // namespace

void StickCamera::registerOverrides(Game &game) {
  psx::cpu::installNativeOverride(game.core, kCameraManualInputAddress, "c12::StickCamera", manualInputOverride);
}

void StickCamera::manualInputOverride(Core *host) {
  Core &core = *host;
  const auto runOriginal = [&core] {
    psx::cpu::callOriginalToReturn(
        core, kCameraManualInputAddress, psx::cpu::ExecutionBudget::currentTurn(core), "C-12 camera manual input");
  };
  const std::uint32_t controller = core.r[kArgument0];
  if (shooterMode(core).leadCamera(core, controller)) {
    return;
  }
  // The visor and a mounted gun aim by the mouse.
  const std::uint16_t visor = core.mem_r16(kVisorModeAddress);
  const psx::input::MouseSteps mouse =
      visor != 0u ? psx::input::MouseSteps{} : mouseTurn(core).take(core.game->pad.mouseLook(), kMouseStepsPerCount);
  if (!rightStickCameraOn()) {
    runOriginal();
    turnByMouse(core, controller, mouse);
    return;
  }
  // In the shooter mode the click is the visor's.
  if (!shooterModeOn() && (core.mem_r16(kPressedButtonsAddress) & kRecentreButton) != 0u) {
    core.mem_w16(controller + kCameraModeRequest, kCameraModeBehindTarget);
  }
  // Retail orbits the eye the way the stick is pushed: right carries it right, which looks left, and down lowers it,
  // which looks up.
  const std::uint16_t x = core.mem_r16(kPadRightStickX);
  const std::uint16_t y = core.mem_r16(kPadRightStickY);
  // The stick turns a mounted gun, and not the camera behind it.
  const psx::input::CameraLook look =
      visor == kVisorModeGun ? psx::input::CameraLook{}
                             : psx::input::cameraLookFrom({.x = static_cast<double>(static_cast<std::int16_t>(x)),
                                                           .y = -static_cast<double>(static_cast<std::int16_t>(y))});
  core.mem_w16(kPadRightStickX, static_cast<std::uint16_t>(static_cast<std::int16_t>(-look.x)));
  core.mem_w16(kPadRightStickY, static_cast<std::uint16_t>(static_cast<std::int16_t>(look.y)));
  runOriginal();
  core.mem_w16(kPadRightStickX, x);
  core.mem_w16(kPadRightStickY, y);
  turnByMouse(core, controller, mouse);
}

} // namespace c12
