#include "camera/stick_camera.h"

#include "core.h"
#include "execution_control.h"
#include "facts/title_facts.h"
#include "game.h"
#include "native_dispatch.h"
#include "title/enhancements.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace c12 {

namespace {

constexpr std::uint32_t kArgument0 = 4;
// The guest's stick axes run -128..127; the host's run -32768..32767.
constexpr int kAxisShift = 8;
// The tail runs when the curve's magnitude is past this (the guest's own test).
constexpr std::uint32_t kMagnitudeThreshold = 0x1E;
constexpr int kCurveLast = 31;
constexpr int kCurveLengthShift = 2;
constexpr std::int32_t kDistanceRatioMax = 0x1000;
constexpr std::int32_t kDistanceRatioBias = 0x400;
// The pitch the targets are made in is offset by a quarter turn.
constexpr std::int32_t kPitchBias = 0x400;
constexpr std::int32_t kPitchMin = 0x20;
constexpr std::int32_t kPitchMax = 0x7E0;
constexpr std::int32_t kAngleMask = 0xFFF;

} // namespace

void StickCamera::registerOverrides(Game &game) {
  psx::cpu::installNativeOverride(game.core, kCameraManualInputAddress, "c12::StickCamera", manualInputOverride);
}

void StickCamera::manualInputOverride(Core *host) {
  Core &core = *host;
  const std::uint32_t camera = core.r[kArgument0];
  const psx::input::StickAxes stick = core.game->pad.rightStick();
  const int x = std::clamp(stick.x >> kAxisShift, -128, 127);
  const int y = std::clamp(stick.y >> kAxisShift, -128, 127);
  const int length = static_cast<int>(std::sqrt(static_cast<double>(x * x + y * y)));
  const std::uint32_t curve = kStickMagnitudeCurveAddress + static_cast<std::uint32_t>(std::min(kCurveLast, length >> kCurveLengthShift));
  const std::int32_t baseDistance = core.mem_r16s(camera + kCameraBaseDistance);
  const bool manual = rightStickCameraOn() && core.mem_r8(curve) > kMagnitudeThreshold && baseDistance != 0;
  if (!manual) {
    psx::cpu::callOriginalToReturn(
        core, kCameraManualInputAddress, psx::cpu::ExecutionBudget::currentTurn(core), "C-12 camera manual input");
    return;
  }
  std::int32_t ratio = (core.mem_r16s(camera + kCameraDistance) << 12) / baseDistance + kDistanceRatioBias;
  ratio = std::min(ratio, kDistanceRatioMax);
  const std::int32_t yawStep = static_cast<std::int16_t>(((x * 15) >> 5) * ratio >> 12);
  const std::int32_t pitchStep = static_cast<std::int16_t>(((y * 5) >> 4) * ratio >> 12);
  std::uint32_t flags = core.mem_r32(camera + kCameraFollowFlags);
  if (pitchStep != 0) {
    const std::int32_t pitch = ((core.mem_r16s(camera + kCameraPitch) + kPitchBias) & kAngleMask) + pitchStep;
    const std::int32_t target = std::clamp(pitch, kPitchMin, kPitchMax);
    core.mem_w16(camera + kCameraManualPitchTarget, static_cast<std::uint16_t>((target - kPitchBias) & kAngleMask));
    flags |= kCameraManualPitchFlag;
  }
  if (yawStep != 0) {
    core.mem_w16(camera + kCameraManualYawTarget,
                 static_cast<std::uint16_t>((core.mem_r16s(camera + kCameraYaw) - yawStep) & kAngleMask));
    flags |= kCameraManualYawFlag;
  }
  core.mem_w32(camera + kCameraFollowFlags, flags & ~kCameraAutoYawFlag);
}

} // namespace c12
