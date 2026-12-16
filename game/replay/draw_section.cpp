#include "replay/draw_section.h"

#include "core.h"
#include "facts/title_facts.h"
#include "guest_redraw.h"
#include "render/camera_depth.h"
#include "render/visor_frame.h"
#include "runtime/session.h"

#include <algorithm>

namespace c12 {
namespace {

constexpr std::uint32_t kAddressMask = 0x00FFFFFFu;

// Links `packet` into the ordering-table slot as the guest's AddPrim does, keeping both tag length bytes.
void addPrim(Core &core, psx::present::GuestRedraw &redraw, std::uint32_t slot, std::uint32_t packet) {
  const std::uint32_t link = core.mem_r32(slot);
  redraw.writeWord(packet, (core.mem_r32(packet) & ~kAddressMask) | (link & kAddressMask));
  redraw.writeWord(slot, (link & ~kAddressMask) | (packet & kAddressMask));
}

} // namespace

std::optional<std::uint32_t> DrawSection::draw(Core &core, psx::present::GuestRedraw &redraw) const {
  const std::array<std::uint32_t, 1> mode{core.mem_r32(kGameModeAddress)};
  if (!redraw.run(kDrawSectionAddress, mode)) {
    return std::nullopt;
  }
  // DrawOTag walks the table being built from its last entry; a long table is spliced into the camera's own first.
  const std::uint32_t camera = core.mem_r32(kCameraPointerAddress);
  std::uint32_t head = spliceLongTable(core, [&redraw](std::uint32_t address, std::uint32_t word) {
    redraw.writeWord(address, word);
  });
  if (head == 0u) {
    head = orderingTableHead(core.mem_r32(camera + kCameraBuildTable), core.mem_r16(camera + kCameraTableLength));
  }
  // The submit's draw environment (a cutscene's letterbox) belongs to the chain DrawOTag walks.
  if ((core.mem_r32(camera + kCameraFlags) & 1u) == 0u) {
    const std::uint32_t environment =
        camera + kCameraDrawEnvironment + core.mem_r32(kBufferParityAddress) * kCameraDrawEnvironmentStride;
    addPrim(core, redraw, head, environment);
    addPrim(core, redraw, head, environment + kCameraDrawEnvironmentPair);
  }
  // The redraw sees only its own host packets, so the visor's frame moves again for it.
  visorFrame(core).anchor(core, head);
  if (std::ranges::find(heads_, head) == heads_.end()) {
    heads_ = {heads_[1], head};
  }
  return head;
}

bool DrawSection::linked(std::uint32_t head) const {
  return head != 0u && std::ranges::find(heads_, head) != heads_.end();
}

} // namespace c12
