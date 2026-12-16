#include "render/camera_depth.h"

#include "core.h"
#include "facts/title_facts.h"
#include "game.h"
#include "gte.h"
#include "gte_registers.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "runtime/session.h"
#include "title/enhancements.h"

#include <lucent/log.h>

#include <algorithm>
#include <array>
#include <limits>

namespace c12 {

namespace {

constexpr std::uint32_t kA0 = 4;
constexpr std::uint32_t kA1 = 5;
constexpr std::uint32_t kA2 = 6;

// Camera_SetDepthRange makes the range 1 << (kDepthRangeBits - n).
constexpr std::uint32_t kDepthRangeBits = 15;

// SetFogNearFar leaves the depth cue as it was for a narrower fog.
constexpr std::int32_t kFogMinimumSpan = 100;

// MAC0 at full fog: IR0 is MAC0 >> 12, clamped to 0x1000.
constexpr std::int64_t kFullFog = std::int64_t{0x1000} << 12;

// Sets the main camera's range for the current draw distance before the binder copies its shift to the scratchpad;
// the range stays on the camera because the model, effect and sprite draws after the binder read it there.
void bind(Core &core, std::uint32_t binder, const char *owner) {
  const std::uint32_t camera = core.r[kA0];
  if (camera != 0 && camera == core.mem_r32(kCameraPointerAddress)) {
    if (const std::optional<std::uint32_t> retail = cameraDepthRanges(core).retail(camera)) {
      const std::uint32_t n = grownDepthRange(*retail, currentDrawDistance());
      if (core.mem_r16(camera + kCameraDepthRange) != (1u << (kDepthRangeBits - n))) {
        const std::array<std::uint32_t, 4> arguments{core.r[kA0], core.r[kA1], core.r[kA2], core.r[kA2 + 1]};
        cameraDepthRanges(core).setGrowing(true);
        psx::cpu::callGuestNow(core, "c12 camera depth range", kCameraSetDepthRangeAddress, camera, n);
        cameraDepthRanges(core).setGrowing(false);
        std::copy(arguments.begin(), arguments.end(), &core.r[kA0]);
      }
    }
  }
  psx::cpu::callOriginalToReturn(core, binder, psx::cpu::ExecutionBudget::currentTurn(core), owner);
}

} // namespace

void CameraDepthRanges::record(std::uint32_t camera, std::uint32_t n) {
  if (growing_) {
    return;
  }
  for (Entry &entry : entries_) {
    if (entry.camera == camera) {
      entry.n = n;
      return;
    }
  }
  entries_.push_back({camera, n});
}

std::optional<std::uint32_t> CameraDepthRanges::retail(std::uint32_t camera) const {
  for (const Entry &entry : entries_) {
    if (entry.camera == camera) {
      return entry.n;
    }
  }
  return std::nullopt;
}

std::uint32_t grownDepthRange(std::uint32_t n, const psx::game::DrawDistance &distance) {
  constexpr std::int64_t kRetail = 100;
  std::uint32_t grown = n;
  while (grown > 0 && (kRetail << (n - grown)) < distance.scale(kRetail)) {
    --grown;
  }
  return grown;
}

DepthCue stretchedDepthCue(DepthCue retail, const psx::game::DrawDistance &distance) {
  const std::int64_t wanted = distance.scale(retail.dqa);
  const std::int64_t dqa = std::clamp<std::int64_t>(
      wanted, std::numeric_limits<std::int16_t>::min(), std::numeric_limits<std::int16_t>::max());
  if (dqa == wanted) {
    return {static_cast<std::int32_t>(dqa), retail.dqb};
  }
  // Full fog lies where DQB + DQA * q reaches kFullFog, q falling as 1 / z; with DQA short of the wanted one by
  // dqa / wanted, DQB short of full fog by the same ratio keeps that point at the stretched far.
  const std::int64_t dqb = kFullFog - (kFullFog - retail.dqb) * dqa / wanted;
  return {static_cast<std::int32_t>(dqa),
          static_cast<std::int32_t>(std::clamp<std::int64_t>(
              dqb, std::numeric_limits<std::int32_t>::min(), std::numeric_limits<std::int32_t>::max()))};
}

void installCameraDepthOverrides(Game &game) {
  psx::cpu::installNativeOverride(
      game.core, kCameraSetDepthRangeAddress, "c12::cameraSetDepthRange", cameraSetDepthRange);
  psx::cpu::installNativeOverride(game.core, kCameraDrawListsAddress, "c12::cameraDrawLists", cameraDrawLists);
  psx::cpu::installNativeOverride(game.core, kCameraApplyAddress, "c12::cameraApply", cameraApply);
  psx::cpu::installNativeOverride(game.core, kSetFogNearFarAddress, "c12::setFogNearFar", setFogNearFar);
  lucent::info("c12-draw",
               "installed camera depth owners at 0x{:08X}, 0x{:08X}, 0x{:08X} and 0x{:08X}",
               kCameraSetDepthRangeAddress,
               kCameraDrawListsAddress,
               kCameraApplyAddress,
               kSetFogNearFarAddress);
}

void cameraSetDepthRange(Core *host) {
  Core &core = *host;
  cameraDepthRanges(core).record(core.r[kA0], core.r[kA1]);
  psx::cpu::callOriginalToReturn(
      core, kCameraSetDepthRangeAddress, psx::cpu::ExecutionBudget::currentTurn(core), "c12 camera depth range");
}

void cameraDrawLists(Core *host) {
  bind(*host, kCameraDrawListsAddress, "c12 camera draw lists");
}

void cameraApply(Core *host) {
  bind(*host, kCameraApplyAddress, "c12 camera apply");
}

// The binders pass the camera's own near, far and H; only the main camera's depth cue is stretched.
void setFogNearFar(Core *host) {
  Core &core = *host;
  const std::int32_t near = static_cast<std::int32_t>(core.r[kA0]);
  const std::int32_t far = static_cast<std::int32_t>(core.r[kA1]);
  const std::uint32_t projection = core.r[kA2];
  psx::cpu::callOriginalToReturn(
      core, kSetFogNearFarAddress, psx::cpu::ExecutionBudget::currentTurn(core), "c12 set fog near far");
  const psx::game::DrawDistance distance = currentDrawDistance();
  const std::uint32_t camera = core.mem_r32(kCameraPointerAddress);
  if (!distance.increased() || camera == 0 || far - near < kFogMinimumSpan ||
      near != static_cast<std::int32_t>(core.mem_r32(camera + kCameraFogNear)) ||
      far != static_cast<std::int32_t>(core.mem_r32(camera + kCameraFogFar)) ||
      (projection & 0xFFFFu) != core.mem_r16(camera + kCameraProjection)) {
    return;
  }
  const DepthCue cue = stretchedDepthCue({static_cast<std::int16_t>(core.gte().readControl(psx::gte::kDqa)),
                                          static_cast<std::int32_t>(core.gte().readControl(psx::gte::kDqb))},
                                         distance);
  core.gte().writeControl(psx::gte::kDqa, static_cast<std::uint32_t>(cue.dqa));
  core.gte().writeControl(psx::gte::kDqb, static_cast<std::uint32_t>(cue.dqb));
}

} // namespace c12
