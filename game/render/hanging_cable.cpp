#include "render/hanging_cable.h"

#include "core.h"
#include "emit_memory.h"
#include "facts/title_facts.h"
#include "game.h"
#include "gte.h"
#include "gte_registers.h"
#include "native_dispatch.h"
#include "widescreen/canvas_widening.h"

#include <lucent/log.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace c12 {
namespace {

constexpr std::uint32_t kA0 = 4;

// The drawer's first words, none of them relocated: its frame, its saves and its load of the texture table.
constexpr std::array<std::uint32_t, 15> kDrawerWords = {0x27BDFF98u,
                                                        0xAFBE0060u,
                                                        0x03A0F021u,
                                                        0x3C02800Fu,
                                                        0xAFBF0064u,
                                                        0xAFB7005Cu,
                                                        0xAFB60058u,
                                                        0xAFB50054u,
                                                        0xAFB40050u,
                                                        0xAFB3004Cu,
                                                        0xAFB20048u,
                                                        0xAFB10044u,
                                                        0xAFB00040u,
                                                        0xAFC40068u,
                                                        0x8C4508E0u};

// The cable: its points (SVECTORs), the last one's index, flags, the piece left out and its kind, which has the width
// and texture.
constexpr std::uint32_t kCablePoints = 0x4;
constexpr std::uint32_t kCableLast = 0xC;
constexpr std::uint32_t kCableFlags = 0xE;
constexpr std::uint16_t kCablePieceMissing = 0x10;
constexpr std::uint32_t kCableMissingPiece = 0x10;
constexpr std::uint32_t kCableKind = 0x1C;
constexpr std::uint32_t kKindHalfWidth = 0x1A;
constexpr std::uint32_t kKindTexture = 0x1C;
constexpr std::uint32_t kPointStride = 8;

// Camera words: the view matrix and the camera position.
constexpr std::uint32_t kCameraView = 0xA4;
constexpr std::uint32_t kCameraPosition = 0xB8;

constexpr std::uint32_t kPacketLimitAddress = 0x1F800070u;
constexpr std::uint32_t kPieceBytes = 0x28;
constexpr std::uint32_t kPieceTag = 0x09000000u;
constexpr std::uint32_t kPieceColour = 0x2C606060u;
constexpr std::int32_t kNearestSlot = 3;
constexpr float kScreenWidth = 512.0f;
constexpr float kScreenHeight = 240.0f;

struct Offset {
  float x = 0.0f;
  float y = 0.0f;
};

struct Point {
  psx::gte::ProjectedVertex screen;
  std::int32_t slot = 0;
  // Across the cable, as long as its half width: of the piece that ends here, then of the joint.
  Offset across;
};

bool isDrawer(Core &core, std::uint32_t address) {
  for (std::uint32_t i = 0; i < kDrawerWords.size(); ++i) {
    if (core.mem_r32(address + i * 4u) != kDrawerWords[i]) {
      return false;
    }
  }
  return true;
}

void loadView(Core &core, std::uint32_t camera) {
  for (std::uint32_t i = 0; i < psx::gte::kRotationWords; ++i) {
    core.gte().writeControl(psx::gte::kRotation + i, core.mem_r32(camera + kCameraView + i * 4u));
  }
  const auto negated = [&](std::uint32_t axis) {
    return (0u - core.mem_r16(camera + kCameraPosition + axis * 4u)) & 0xFFFFu;
  };
  core.gte().writeData(psx::gte::kVxy0, negated(0) | negated(1) << 16u);
  core.gte().writeData(psx::gte::kVz0, negated(2));
  core.gte().execute(psx::gte::kMvmvaRtV0);
  for (std::uint32_t i = 0; i < psx::gte::kTranslationWords; ++i) {
    core.gte().writeControl(psx::gte::kTranslationX + i, core.gte().readData(psx::gte::kMac1 + i));
  }
}

// Turns `across` (the piece's direction turned a quarter) into the half width at `slot`, at least a pixel long.
Offset halfWidthAt(Offset across, std::int32_t slot, float projection) {
  if (slot > 0) {
    across.x *= projection / static_cast<float>(slot);
    across.y *= projection / static_cast<float>(slot);
  }
  const float length = std::hypot(across.x, across.y);
  if (length > 0.0f && length < 1.0f) {
    across.x /= length;
    across.y /= length;
  }
  return across;
}

std::vector<Point> projectPoints(Core &core, std::uint32_t cable, std::uint32_t camera, std::uint32_t last) {
  const std::uint32_t source = core.mem_r32(cable + kCablePoints);
  const std::uint32_t shift = core.mem_r16(camera + kCameraTableShift) & 31u;
  const float halfWidth = static_cast<float>(core.mem_r16s(core.mem_r32(cable + kCableKind) + kKindHalfWidth));
  std::vector<Point> points(last + 1u);
  for (std::uint32_t i = 0; i <= last; ++i) {
    core.gte().writeData(psx::gte::kVxy0, core.mem_r32(source + i * kPointStride));
    core.gte().writeData(psx::gte::kVz0, core.mem_r32(source + i * kPointStride + 4u));
    core.gte().execute(psx::gte::kRtps);
    points[i].screen = core.gte().projected(2);
    points[i].slot = static_cast<std::int32_t>(core.gte().readData(psx::gte::kSz3)) >> shift;
    if (i == 0) {
      continue;
    }
    const GtePlace from = points[i - 1u].screen.place();
    const GtePlace to = points[i].screen.place();
    const float length = std::hypot(to.x - from.x, to.y - from.y);
    if (length > 0.0f) {
      points[i].across = {(from.y - to.y) * halfWidth / length, (to.x - from.x) * halfWidth / length};
    }
  }
  points[0].across = points[1].across;
  return points;
}

psx::gte::ProjectedVertex beside(const Point &point, Offset offset) {
  GtePlace place = point.screen.place();
  place.x += offset.x;
  place.y += offset.y;
  return psx::gte::ProjectedVertex::nearest(place);
}

// Both ends past the same edge of the picture.
bool outside(const Point &a, const Point &b, float margin) {
  const GtePlace from = a.screen.place();
  const GtePlace to = b.screen.place();
  return (from.x < -margin && to.x < -margin) || (from.x > kScreenWidth + margin && to.x > kScreenWidth + margin) ||
         (from.y < 0.0f && to.y < 0.0f) || (from.y > kScreenHeight && to.y > kScreenHeight);
}

void drawCable(Core &core, std::uint32_t cable) {
  const std::uint32_t camera = core.mem_r32(kCameraPointerAddress);
  loadView(core, camera);
  const std::int32_t count = core.mem_r16s(cable + kCableLast);
  if (count <= 0) {
    return;
  }
  const auto last = static_cast<std::uint32_t>(count);
  std::uint32_t packet = core.mem_r32(kPacketCursorAddress);
  if (packet + last * kPieceBytes >= core.mem_r32(kPacketLimitAddress)) {
    return;
  }
  const std::vector<Point> points = projectPoints(core, cable, camera, last);
  const auto projection = static_cast<float>(core.mem_r16(camera + kCameraProjection));
  const auto margin =
      static_cast<float>(widenedWindowMargin(static_cast<std::int32_t>(kScreenWidth), canvasWidths(core)));
  const std::uint32_t tables = core.mem_r32(kWorldAttributeTableAddress);
  const std::uint32_t texture =
      core.mem_r32(tables + core.mem_r32(core.mem_r32(cable + kCableKind) + kKindTexture) * 4u);
  const bool pieceMissing = (core.mem_r16(cable + kCableFlags) & kCablePieceMissing) != 0;
  const std::int32_t missingPiece = core.mem_r16s(cable + kCableMissingPiece);
  const std::int32_t slots = core.mem_r16(camera + kCameraTableLength);
  const std::uint32_t table = core.mem_r32(camera + kCameraBuildTable);
  const psx::present::EmitMemory memory(core);

  Offset before = halfWidthAt(points[0].across, points[0].slot, projection);
  for (std::uint32_t i = 0; i < last; ++i) {
    const Point &from = points[i];
    const Point &to = points[i + 1u];
    Offset joint = to.across;
    if (i + 1u < last) {
      joint = {(joint.x + points[i + 2u].across.x) / 2.0f, (joint.y + points[i + 2u].across.y) / 2.0f};
    }
    const Offset after = halfWidthAt(joint, to.slot, projection);
    const Offset start = before;
    before = after;
    const std::int32_t slot = (from.slot + to.slot) >> 1;
    if (outside(from, to, margin) || (pieceMissing && missingPiece == static_cast<std::int32_t>(i)) ||
        slot < kNearestSlot || slot >= slots) {
      continue;
    }
    memory.storeVertex(packet + 0x8u, beside(from, start));
    memory.storeVertex(packet + 0x10u, beside(to, after));
    memory.storeVertex(packet + 0x18u, beside(from, {-start.x, -start.y}));
    memory.storeVertex(packet + 0x20u, beside(to, {-after.x, -after.y}));
    if (texture != 0) {
      core.mem_w32(packet + 0xCu, core.mem_r32(texture + 0x4u));
      core.mem_w32(packet + 0x14u, core.mem_r32(texture + 0x8u));
      core.mem_w16(packet + 0x1Cu, core.mem_r16(texture + 0xCu));
      core.mem_w16(packet + 0x24u, core.mem_r16(texture + 0xEu));
    }
    core.mem_w32(packet + 4u, kPieceColour);
    const std::uint32_t entry = table + static_cast<std::uint32_t>(slot) * 4u;
    const std::uint32_t next = core.mem_r32(entry);
    core.mem_w32(packet, kPieceTag | (next & 0xFFFFFFu));
    core.mem_w32(entry, (next & 0xFF000000u) | (packet & 0xFFFFFFu));
    packet += kPieceBytes;
    core.mem_w32(kPacketCursorAddress, packet);
  }
}

void cableDraw(Core *host) {
  Core &core = *host;
  const std::uint32_t entry = core.active_native_address;
  if (!isDrawer(core, entry)) {
    // A module replaced since the last frame start has other code here.
    psx::cpu::callOriginalOrPropagate(core, entry);
    return;
  }
  drawCable(core, core.r[kA0]);
}

} // namespace

void HangingCable::frameStart(Core &core) {
  const std::uint32_t base = core.mem_r32(kModuleSlotAddress);
  const std::uint32_t physical = base & 0x1FFFFFFFu;
  if (physical < kGuestCodeModuleWindow.begin || physical + kModuleHeaderBytes >= kGuestCodeModuleWindow.end) {
    return;
  }
  const auto image = core.imageCatalog().resolve(base);
  if (!image) {
    return;
  }
  Module module{.base = base, .image = *image, .header = {}};
  for (std::uint32_t i = 0; i < kHeaderWords; ++i) {
    module.header[i] = core.mem_r32(base + i * 4u);
  }
  if (searched_ == module) {
    return;
  }
  if (searched_ && drawer_ != 0 && searched_->image == *image) {
    psx::cpu::removeNativeOverride(core, drawer_);
  }
  searched_ = module;
  drawer_ = 0;
  const std::uint32_t end = std::min(physical + module.header[kModuleCodeBytes / 4u], kGuestCodeModuleWindow.end);
  for (std::uint32_t at = physical; at + kDrawerWords.size() * 4u <= end; at += 4u) {
    const std::uint32_t address = 0x80000000u | at;
    if (isDrawer(core, address) && psx::cpu::tryInstallNativeOverride(core, address, "c12::hangingCable", cableDraw)) {
      drawer_ = address;
      lucent::info("c12-wide", "installed hanging cable drawer at 0x{:08X}", address);
      return;
    }
  }
}

} // namespace c12
