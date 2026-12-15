#include "camera/stick_camera.h"

#include "core.h"
#include "execution_control.h"
#include "facts/title_facts.h"
#include "game.h"
#include "native_dispatch.h"
#include "title/enhancements.h"

namespace c12 {

namespace {

constexpr std::uint32_t kArgument0 = 4;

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
  if (!rightStickCameraOn()) {
    runOriginal();
    return;
  }
  const std::uint32_t controller = core.r[kArgument0];
  if ((core.mem_r16(kPressedButtonsAddress) & kRecentreButton) != 0u) {
    core.mem_w16(controller + kCameraModeRequest, kCameraModeBehindTarget);
  }
  const std::uint16_t y = core.mem_r16(kPadRightStickY);
  core.mem_w16(kPadRightStickY, static_cast<std::uint16_t>(-static_cast<std::int16_t>(y)));
  runOriginal();
  core.mem_w16(kPadRightStickY, y);
}

} // namespace c12
