#include "render/visor_frame.h"

#include "core.h"
#include "facts/title_facts.h"
#include "game.h"
#include "guest_widescreen_projection.h"
#include "native_dispatch.h"
#include "render/camera_depth.h"
#include "runtime/session.h"
#include "title/enhancements.h"

#include <lucent/log.h>

namespace c12 {

void VisorFrame::registerOverrides(Game &game) {
  psx::cpu::installNativeOverride(game.core, kScreenEffectDrawAddress, "c12::VisorFrame effect", effectOverride);
  psx::cpu::installNativeOverride(game.core, kVisorDrawAddress, "c12::VisorFrame", visorOverride);
  psx::cpu::installNativeOverride(game.core, kGunFrameDrawAddress, "c12::VisorFrame gun", gunOverride);
  lucent::info("c12-wide", "installed visor frame owner at 0x{:08X}", kVisorDrawAddress);
}

void VisorFrame::effectOverride(Core *host) {
  Core &core = *host;
  visorFrame(core).lines_.reset();
  psx::cpu::callOriginalToReturn(
      core, kScreenEffectDrawAddress, psx::cpu::ExecutionBudget::currentTurn(core), "C-12 screen effect");
}

void VisorFrame::visorOverride(Core *host) {
  if (!clearVisorOn()) {
    draw(*host, kVisorDrawAddress, kVisorFrameLines);
  }
}

void VisorFrame::gunOverride(Core *host) {
  draw(*host, kGunFrameDrawAddress, kGunFrameLines);
}

void VisorFrame::draw(Core &core, std::uint32_t function, std::uint32_t lines) {
  const std::uint32_t cursor = core.mem_r32(kPacketCursorAddress);
  const bool fits = cursor + lines * kFrameLineBytes < core.mem_r32(kPacketEndAddress);
  const std::uint32_t root =
      orderingTableRoot(core, core.mem_r32(kDrawTableAddress), core.mem_r16(kDrawTableLengthAddress));
  psx::cpu::callOriginalToReturn(core, function, psx::cpu::ExecutionBudget::currentTurn(core), "C-12 visor frame");
  VisorFrame &frame = visorFrame(core);
  frame.lines_ = fits ? std::optional<Lines>(Lines{.root = root, .first = cursor, .count = lines}) : std::nullopt;
  frame.anchor(core, root);
}

void VisorFrame::anchor(Core &core, std::uint32_t root) const {
  const psx::present::HorizontalMargins edges = psx::present::frameWindows(core).drawn;
  if (!lines_ || lines_->root != root || edges.total() == 0) {
    return;
  }
  for (std::uint32_t line = 0; line < lines_->count; ++line) {
    const std::uint32_t packet = lines_->first + line * kFrameLineBytes;
    if (const std::uint16_t x = core.mem_r16(packet + kFrameLineX); x == 0u) {
      core.hostPackets.moveX(core, root, packet, -edges.left);
    } else if (x == kFrameRightX) {
      core.hostPackets.moveX(core, root, packet, edges.right);
    }
  }
}

} // namespace c12
