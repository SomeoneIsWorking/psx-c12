#include "render/static_screen.h"

#include "core.h"
#include "facts/title_facts.h"
#include "game.h"
#include "guest_widescreen_projection.h"
#include "native_dispatch.h"
#include "render/camera_depth.h"

#include <lucent/log.h>

#include <array>
#include <cstdint>

namespace c12 {
namespace {

// Words after a packet's tag: draw mode, colour and code, position, and for a sprite texel, palette and size; a tile's
// size follows its position.
constexpr std::uint32_t kSpriteWords = 5;
constexpr std::uint32_t kTileWords = 4;
constexpr std::uint32_t kPosition = 2;
constexpr std::uint32_t kTileSize = 3;
constexpr std::uint32_t kCodeByte = 0xBu;
constexpr std::uint8_t kSpriteCode = 0x66u;
constexpr std::uint8_t kTileCode = 0x62u;
constexpr std::int32_t kBufferColumns = 512;

template <std::uint32_t Count> std::array<std::uint32_t, Count> packetWords(Core &core, std::uint32_t packet) {
  std::array<std::uint32_t, Count> words{};
  for (std::uint32_t i = 0; i < Count; ++i) {
    words[i] = core.mem_r32(packet + 4u + i * 4u);
  }
  return words;
}

std::uint32_t moved(std::uint32_t position, std::int32_t columns) {
  return (position & 0xFFFF0000u) | ((position + static_cast<std::uint32_t>(columns)) & 0xFFFFu);
}

void repeat(Core &core, std::uint32_t root, std::uint32_t sprite, const psx::present::HorizontalMargins &edges) {
  std::array<std::uint32_t, kSpriteWords> words = packetWords<kSpriteWords>(core, sprite);
  const std::uint32_t position = words[kPosition];
  const std::int32_t left = static_cast<std::int16_t>(position);
  const std::int32_t width = static_cast<std::int16_t>(words[kSpriteWords - 1u]);
  const auto draw = [&](std::int32_t columns) {
    words[kPosition] = moved(position, columns);
    core.hostPackets.insertAfter(core, root, sprite, {words, {}}, kStaticDrawAddress);
  };
  if (left + width > kBufferColumns - edges.left) {
    draw(-kBufferColumns);
  }
  if (left < edges.right) {
    draw(kBufferColumns);
  }
}

void staticDraw(Core *host) {
  Core &core = *host;
  psx::cpu::callOriginalToReturn(
      core, kStaticDrawAddress, psx::cpu::ExecutionBudget::currentTurn(core), "C-12 static screen");
  const psx::present::HorizontalMargins edges = psx::present::frameWindows(core).drawn;
  const std::uint32_t tile = core.mem_r32(kPacketCursorAddress) - kStaticTileBytes;
  if (edges.total() == 0 || core.mem_r8(tile + kCodeByte) != kTileCode) {
    return;
  }
  const std::uint32_t camera = core.mem_r32(kCameraPointerAddress);
  const std::uint32_t root =
      orderingTableRoot(core, core.mem_r32(camera + kCameraBuildTable), core.mem_r16(camera + kCameraTableLength));
  std::array<std::uint32_t, kTileWords> words = packetWords<kTileWords>(core, tile);
  words[kPosition] = moved(words[kPosition], -edges.left);
  words[kTileSize] += static_cast<std::uint32_t>(edges.total());
  core.hostPackets.replace(core, root, tile, words);
  // The sprites, each with its palette upload behind it, lie end to end below the tile.
  for (std::uint32_t sprite = tile - kStaticSpriteBytes;
       core.mem_r8(sprite + kCodeByte) == kSpriteCode && core.mem_r32(sprite + kStaticUploadCommand) == kUploadCommand;
       sprite -= kStaticSpriteBytes) {
    repeat(core, root, sprite, edges);
  }
}

} // namespace

void installStaticScreen(Game &game) {
  psx::cpu::installNativeOverride(game.core, kStaticDrawAddress, "c12::staticScreen", staticDraw);
  lucent::info("c12-wide", "installed static screen owner at 0x{:08X}", kStaticDrawAddress);
}

} // namespace c12
