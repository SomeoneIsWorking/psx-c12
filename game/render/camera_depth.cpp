#include "render/camera_depth.h"

#include "core.h"
#include "facts/title_facts.h"
#include "game.h"
#include "gte.h"
#include "gte_registers.h"
#include "guest_memory_map.h"
#include "native_dispatch.h"
#include "replay/draw_section.h"
#include "runtime/session.h"
#include "title/enhancements.h"

#include <lucent/log.h>

#include <algorithm>
#include <cstdlib>
#include <limits>

namespace c12 {

namespace {

constexpr std::uint32_t kA0 = 4;
constexpr std::uint32_t kA1 = 5;
constexpr std::uint32_t kA2 = 6;

constexpr std::uint32_t kAddressMask = 0x00FFFFFFu;
constexpr std::uint32_t kChainEnd = kAddressMask;

// The camera's range and the GTE's SZ are 16 bits.
constexpr std::int64_t kDepthLimit = 0xFFFF;

// The title data window: the long table, then the copy of the drawing camera a range-sized effect reads, then
// `LongTableContinuity`'s mark. The table's
// 24-bit links are its offsets, all below 0x10000, where main RAM is the kernel's below the executable and holds no
// packet.
constexpr std::uint32_t kLongTableAddress = psx::kExpansion1PhysicalBase;
constexpr std::uint32_t kLongTableBytes = 0x10000;
constexpr std::uint32_t kLongTableEntries = kLongTableBytes / 4;
constexpr std::uint32_t kRetailCameraAddress = kLongTableAddress + kLongTableBytes;
constexpr std::uint32_t kMarkAddress = kRetailCameraAddress + kCameraRecordBytes;
constexpr std::uint32_t kWindowBytes = kLongTableBytes + kCameraRecordBytes + 8u;

// A walk longer than every node the packet pool and the table can hold has met a cycle.
constexpr std::uint32_t kMaxChainNodes = (kPacketPoolHigh - kPacketPoolLow) / 4 + kLongTableEntries;

// SetFogNearFar leaves the depth cue as it was for a narrower fog.
constexpr std::int32_t kFogMinimumSpan = 100;

// MAC0 at full fog: IR0 is MAC0 >> 12, clamped to 0x1000.
constexpr std::int64_t kFullFog = std::int64_t{0x1000} << 12;

std::uint32_t retailLength(Core &core, std::uint32_t camera) {
  return 1u << core.mem_r16(camera + kCameraTableLog2);
}

std::uint32_t retailRange(Core &core, std::uint32_t camera) {
  return retailLength(core, camera) << core.mem_r16(camera + kCameraTableShift);
}

// Bounds a walk of the camera ring, which a mission fills with a handful.
constexpr std::uint32_t kMaxCameras = 64;

// The main camera while it is live; 0 once its record is freed.
std::uint32_t mainCamera(Core &core) {
  const std::uint32_t camera = core.mem_r32(kCameraPointerAddress);
  std::uint32_t record = core.mem_r32(kCameraListAddress);
  for (std::uint32_t walked = 0; camera != 0 && record != kCameraListAddress && walked < kMaxCameras; ++walked) {
    if (record == camera) {
      return camera;
    }
    record = core.mem_r32(record);
  }
  return 0;
}

bool drawsLong(Core &core, std::uint32_t camera) {
  return camera != 0 && core.mem_r32(camera + kCameraBuildTable) == kLongTableAddress;
}

// The camera's own build table, the one Gfx_SwapAndSubmit hands to DrawOTag this buffer parity.
std::uint32_t ownBuildTable(Core &core, std::uint32_t camera) {
  return core.mem_r32(camera + kCameraTables + core.mem_r32(kBufferParityAddress) * 4u);
}

// Clears the long table to the length that covers the stretched range at the camera's shift (as ClearOTagR does), and
// makes it the camera's build table with that length and the stretched far as its range.
void lengthen(Core &core, std::uint32_t camera, const psx::game::DrawDistance &distance) {
  farPackets(core).clear();
  const std::uint32_t shift = core.mem_r16(camera + kCameraTableShift);
  const std::int64_t far = std::min<std::int64_t>(distance.scale(retailRange(core, camera)), kDepthLimit);
  const auto length = static_cast<std::uint32_t>(
      std::min<std::int64_t>((far + (std::int64_t{1} << shift) - 1) >> shift, kLongTableEntries));
  core.mem_w32(kLongTableAddress, kChainEnd);
  for (std::uint32_t entry = 1; entry < length; ++entry) {
    core.mem_w32(kLongTableAddress + entry * 4u, (kLongTableAddress + (entry - 1u) * 4u) & kAddressMask);
  }
  core.mem_w32(camera + kCameraBuildTable, kLongTableAddress);
  core.mem_w16(camera + kCameraTableLength, static_cast<std::uint16_t>(length));
  core.mem_w16(camera + kCameraDepthRange, static_cast<std::uint16_t>(far));
}

// The main camera's first bind after a submit lengthens its table while a mission runs, whose frame loop submits
// through Gfx_SwapAndSubmit (the front end's module submits its own way); the binder then copies it to the scratchpad.
void bind(Core &core, std::uint32_t binder, const char *owner) {
  const std::uint32_t camera = core.r[kA0];
  const psx::game::DrawDistance distance = currentDrawDistance();
  if (distance.increased() && core.mem_r32(kSceneStateAddress) == kSceneStateRunning && camera != 0 &&
      camera == mainCamera(core) && !drawsLong(core, camera)) {
    lengthen(core, camera, distance);
  }
  psx::cpu::callOriginalToReturn(core, binder, psx::cpu::ExecutionBudget::currentTurn(core), owner);
}

void cameraDrawLists(Core *host) {
  bind(*host, kCameraDrawListsAddress, "c12 camera draw lists");
}

void cameraApply(Core *host) {
  bind(*host, kCameraApplyAddress, "c12 camera apply");
}

// The camera's own build table, length and range back; the next bind lengthens it again.
void shorten(Core &core, std::uint32_t camera) {
  core.mem_w32(camera + kCameraBuildTable, ownBuildTable(core, camera));
  core.mem_w16(camera + kCameraTableLength, static_cast<std::uint16_t>(retailLength(core, camera)));
  core.mem_w16(camera + kCameraDepthRange, static_cast<std::uint16_t>(retailRange(core, camera)));
}

// The long table goes into the camera's own table before the submit walks it.
void swapAndSubmit(Core *host) {
  Core &core = *host;
  const std::uint32_t camera = mainCamera(core);
  if (drawsLong(core, camera)) {
    spliceLongTable(core, [&core](std::uint32_t address, std::uint32_t word) {
      core.mem_w32(address, word);
    });
    shorten(core, camera);
  }
  psx::cpu::callOriginalToReturn(
      core, kGfxSwapAndSubmitAddress, psx::cpu::ExecutionBudget::currentTurn(core), "c12 swap and submit");
}

// The clear sizes the camera's own tables by its length field, so the field is the retail one first; what the long
// table held is dropped with the rest.
void clearTables(Core *host) {
  Core &core = *host;
  const std::uint32_t camera = core.r[kA0];
  if (camera == mainCamera(core) && drawsLong(core, camera)) {
    shorten(core, camera);
  }
  psx::cpu::callOriginalToReturn(
      core, kCameraClearTablesAddress, psx::cpu::ExecutionBudget::currentTurn(core), "c12 camera clear tables");
}

// A range-sized effect reads its size through the drawing camera and its cull through the camera it is given: for one
// drawn by the lengthened main camera the drawing camera is a copy with the retail range, so it keeps its retail size
// and still culls at the stretched far.
void effectDraw(Core *host) {
  Core &core = *host;
  const std::uint32_t camera = core.r[kA1];
  const std::uint32_t drawing = core.mem_r32(kDrawCameraAddress);
  const bool rangeSized = (core.mem_r32(core.r[kA0] + kEffectFlags) & kEffectRangeSized) != 0;
  if (!rangeSized || camera != drawing || camera != mainCamera(core) || !drawsLong(core, camera)) {
    psx::cpu::callOriginalToReturn(
        core, kEffectDrawAddress, psx::cpu::ExecutionBudget::currentTurn(core), "c12 effect draw");
    return;
  }
  for (std::uint32_t offset = 0; offset < kCameraRecordBytes; offset += 4u) {
    core.mem_w32(kRetailCameraAddress + offset, core.mem_r32(camera + offset));
  }
  core.mem_w16(kRetailCameraAddress + kCameraDepthRange, static_cast<std::uint16_t>(retailRange(core, camera)));
  core.mem_w32(kDrawCameraAddress, kRetailCameraAddress);
  psx::cpu::callOriginalToReturn(
      core, kEffectDrawAddress, psx::cpu::ExecutionBudget::currentTurn(core), "c12 effect draw");
  if (core.mem_r32(kDrawCameraAddress) == kRetailCameraAddress) {
    core.mem_w32(kDrawCameraAddress, drawing);
  }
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
  const std::uint32_t camera = mainCamera(core);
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

} // namespace

bool longTableActive(Core &core) {
  return drawsLong(core, mainCamera(core));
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

LongTableContinuity::Mark LongTableContinuity::read(Core &core) {
  return {core.mem_r32(kFrameCountAddress), core.mem_r32(kPacketCursorAddress)};
}

void LongTableContinuity::frameStart(Core &core) {
  const std::uint32_t camera = mainCamera(core);
  const Mark last{core.mem_r32(kMarkAddress), core.mem_r32(kMarkAddress + 4u)};
  if (last == read(core) || !drawsLong(core, camera)) {
    return;
  }
  const psx::game::DrawDistance distance = currentDrawDistance();
  if (distance.increased()) {
    lengthen(core, camera, distance);
  } else {
    shorten(core, camera);
  }
  lucent::info("c12-draw", "a loaded state's long ordering table built again");
}

void LongTableContinuity::frameEnd(Core &core) {
  const Mark mark = read(core);
  core.mem_w32(kMarkAddress, mark.frame);
  core.mem_w32(kMarkAddress + 4u, mark.packetCursor);
}

RetailDepthRange::RetailDepthRange(Core &core) : core_(core) {
  const std::uint32_t camera = mainCamera(core);
  if (!drawsLong(core, camera)) {
    return;
  }
  camera_ = camera;
  stretched_ = core.mem_r16(camera + kCameraDepthRange);
  core.mem_w16(camera + kCameraDepthRange, static_cast<std::uint16_t>(retailRange(core, camera)));
}

RetailDepthRange::~RetailDepthRange() {
  if (camera_ != 0) {
    core_.mem_w16(camera_ + kCameraDepthRange, stretched_);
  }
}

std::uint32_t orderingTableRoot(Core &core, std::uint32_t table, std::uint32_t length) {
  const std::uint32_t camera = mainCamera(core);
  if (table == kLongTableAddress && drawsLong(core, camera)) {
    return orderingTableHead(ownBuildTable(core, camera), retailLength(core, camera));
  }
  return orderingTableHead(table, length);
}

std::uint32_t spliceLongTable(Core &core, const std::function<void(std::uint32_t, std::uint32_t)> &write) {
  const std::uint32_t camera = mainCamera(core);
  if (!drawsLong(core, camera)) {
    return 0;
  }
  const std::uint32_t root = orderingTableHead(ownBuildTable(core, camera), retailLength(core, camera));
  const std::uint32_t rest = core.mem_r32(root) & kAddressMask;
  const auto relink = [&](std::uint32_t holder, std::uint32_t link) {
    const std::uint32_t word = core.mem_r32(holder);
    if ((word & kAddressMask) != link) {
      write(holder, (word & ~kAddressMask) | link);
    }
  };
  // Each packet is linked from the last one kept, stepping over the long table's own entries.
  FarPackets &far = farPackets(core);
  far.beginSplice();
  std::uint32_t holder = root;
  std::uint32_t next =
      core.mem_r32(orderingTableHead(kLongTableAddress, core.mem_r16(camera + kCameraTableLength))) & kAddressMask;
  for (std::uint32_t nodes = 0; next != kChainEnd; ++nodes) {
    if (nodes == kMaxChainNodes) {
      lucent::error("c12-draw", "long ordering table walk passed {} nodes at 0x{:06X}: a cycle", nodes, next);
      std::abort();
    }
    if (next < kLongTableBytes) {
      far.place(core, kLongTableAddress + next, root, holder);
      next = core.mem_r32(kLongTableAddress + next) & kAddressMask;
      continue;
    }
    relink(holder, next);
    holder = psx::kKseg0Base | next;
    next = core.mem_r32(holder) & kAddressMask;
  }
  relink(holder, rest);
  far.clear();
  return root;
}

void installCameraDepthOverrides(Game &game) {
  game.core.mapTitleData(kWindowBytes, Core::TitleData::Saved);
  psx::cpu::installNativeOverride(game.core, kCameraDrawListsAddress, "c12::cameraDrawLists", cameraDrawLists);
  psx::cpu::installNativeOverride(game.core, kCameraApplyAddress, "c12::cameraApply", cameraApply);
  psx::cpu::installNativeOverride(game.core, kGfxSwapAndSubmitAddress, "c12::swapAndSubmit", swapAndSubmit);
  psx::cpu::installNativeOverride(game.core, kCameraClearTablesAddress, "c12::clearTables", clearTables);
  psx::cpu::installNativeOverride(game.core, kEffectDrawAddress, "c12::effectDraw", effectDraw);
  psx::cpu::installNativeOverride(game.core, kSetFogNearFarAddress, "c12::setFogNearFar", setFogNearFar);
  lucent::info("c12-draw",
               "installed camera depth owners at 0x{:08X}, 0x{:08X}, 0x{:08X}, 0x{:08X}, 0x{:08X} and 0x{:08X}",
               kCameraDrawListsAddress,
               kCameraApplyAddress,
               kGfxSwapAndSubmitAddress,
               kCameraClearTablesAddress,
               kEffectDrawAddress,
               kSetFogNearFarAddress);
}

} // namespace c12
