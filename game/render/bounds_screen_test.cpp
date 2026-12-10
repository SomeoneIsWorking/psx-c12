#include "render/bounds_screen_test.h"

#include "core.h"
#include "execution_control.h"
#include "facts/title_facts.h"
#include "game.h"
#include "gte.h"
#include "gte_registers.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "widescreen/canvas_widening.h"

#include <lucent/log.h>

#include <cstdint>

namespace c12 {

namespace {

constexpr std::uint32_t kV0 = 2;
constexpr std::uint32_t kV1 = 3;
constexpr std::uint32_t kA0 = 4;

// Camera words the sphere test reads: the screen height, H, and the x and y radius scales.
constexpr std::uint32_t kCameraScreenHeight = 0x16;
constexpr std::uint32_t kCameraProjection = 0xC4;
constexpr std::uint32_t kCameraRadiusScaleX = 0x84;
constexpr std::uint32_t kCameraRadiusScaleY = 0x8C;

// Sphere bounds: the radius word, then the centre's VXY and VZ words.
constexpr std::uint32_t kSphereRadius = 0xC;
constexpr std::uint32_t kSphereCentre = 0x10;

// FLAG: SX2/SY2 saturated, and the divide overflow that leaves the radius unprojected.
constexpr std::uint32_t kScreenSaturated = 0x6000;
constexpr std::uint32_t kDivideOverflow = 0x20000;

enum Coverage : std::uint32_t { Outside = 0, Straddles = 1, Inside = 2 };

// The guest's result and the v1 its exit path leaves.
struct SphereResult {
  std::uint32_t coverage;
  std::int32_t v1;
};

std::int32_t windowMargin(Core &core, std::uint32_t camera) {
  return widenedWindowMargin(core.mem_r16s(camera + kCameraScreenWidth), canvasWidths(core));
}

std::int32_t low32(std::int64_t value) {
  return static_cast<std::int32_t>(static_cast<std::uint32_t>(value));
}

SphereResult sphereCoverage(Core &core, std::uint32_t sphere) {
  const std::uint32_t camera = core.mem_r32(kDrawCameraAddress);
  const std::int32_t margin = windowMargin(core, camera);
  const std::int32_t width = core.mem_r16s(camera + kCameraScreenWidth) + 2 * margin;
  const std::int32_t height = core.mem_r16s(camera + kCameraScreenHeight);
  core.gte().writeData(psx::gte::kVxy0, core.mem_r32(sphere + kSphereCentre));
  core.gte().writeData(psx::gte::kVz0, core.mem_r32(sphere + kSphereCentre + 4));
  core.gte().execute(psx::gte::kRtps);
  const std::uint32_t screen = core.gte().projected(2).word();
  const std::int32_t depth = static_cast<std::int32_t>(core.gte().readData(psx::gte::kSz3));
  const std::uint32_t flags = core.gte().readControl(psx::gte::kFlag);
  if (depth <= 0 || (flags & kScreenSaturated) != 0) {
    return {Outside, depth};
  }
  psx::cpu::callGuestNow(core, "c12 sphere screen test", kBoundsRadiusAddress, core.mem_r32(sphere + kSphereRadius));
  std::int32_t radius = static_cast<std::int32_t>(core.r[kV0]);
  if ((flags & kDivideOverflow) == 0) {
    radius = low32(static_cast<std::int64_t>(radius) * core.mem_r16(camera + kCameraProjection)) / depth;
  }
  const std::int32_t rx = low32(static_cast<std::int64_t>(core.mem_r16s(camera + kCameraRadiusScaleX)) * radius) >> 12;
  const std::int32_t ry = low32(static_cast<std::int64_t>(core.mem_r16s(camera + kCameraRadiusScaleY)) * radius) >> 12;
  const std::int32_t x = static_cast<std::int16_t>(screen & 0xFFFF) + margin;
  const std::int32_t y = static_cast<std::int16_t>(screen >> 16);
  if (rx <= x && x < width - rx && ry <= y && y < height - ry) {
    return {Inside, y};
  }
  if (x < -rx || !(x < width + rx) || y < -ry) {
    return {Outside, x};
  }
  return y < height + ry ? SphereResult{Straddles, 1} : SphereResult{Outside, 0};
}

} // namespace

void installBoundsScreenTestOverrides(Game &game) {
  psx::cpu::installNativeOverride(game.core, kBoundsBoxScreenTestAddress, "c12::boxScreenTest", boxScreenTest);
  psx::cpu::installNativeOverride(game.core, kBoundsSphereScreenTestAddress, "c12::sphereScreenTest", sphereScreenTest);
  lucent::info("c12-wide",
               "installed bounds screen tests at 0x{:08X} and 0x{:08X}",
               kBoundsBoxScreenTestAddress,
               kBoundsSphereScreenTestAddress);
}

// The box test reads its left edge as screen x 0 at the GTE's OFX and its right edge as the camera's width, and checks
// no saturation, so moving OFX right by the margin and widening the camera by both margins runs the guest's own body
// over the widened window.
void boxScreenTest(Core *host) {
  Core &core = *host;
  const std::uint32_t camera = core.mem_r32(kDrawCameraAddress);
  const std::uint32_t widthWord = camera + kCameraScreenWidth;
  const std::int32_t width = core.mem_r16s(widthWord);
  const std::int32_t margin = windowMargin(core, camera);
  const psx::cpu::ExecutionBudget budget = psx::cpu::ExecutionBudget::currentTurn(core);
  if (margin == 0) {
    psx::cpu::callOriginalToReturn(core, kBoundsBoxScreenTestAddress, budget, "c12 box screen test");
    return;
  }
  const std::uint32_t offsetX = core.gte().readControl(psx::gte::kOfx);
  core.gte().writeControl(psx::gte::kOfx, offsetX + (static_cast<std::uint32_t>(margin) << 16));
  core.mem_w16(widthWord, static_cast<std::uint16_t>(width + 2 * margin));
  psx::cpu::callOriginalToReturn(core, kBoundsBoxScreenTestAddress, budget, "c12 box screen test");
  core.mem_w16(widthWord, static_cast<std::uint16_t>(width));
  core.gte().writeControl(psx::gte::kOfx, offsetX);
}

// The sphere test is native: it culls on SX2 saturation, which a moved OFX would shift.
void sphereScreenTest(Core *host) {
  Core &core = *host;
  const SphereResult result = sphereCoverage(core, core.r[kA0]);
  core.r[kV0] = result.coverage;
  core.r[kV1] = static_cast<std::uint32_t>(result.v1);
}

} // namespace c12
