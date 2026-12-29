#include "render/hud_anchor.h"

#include "core.h"
#include "facts/title_facts.h"
#include "game.h"
#include "guest_widescreen_projection.h"
#include "hud_anchor_packets.h"
#include "native_dispatch.h"
#include "render/camera_depth.h"
#include "runtime/session.h"
#include "shooter/target_marks.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

#include <lucent/log.h>

namespace c12 {
namespace {

constexpr int kCentreColumn = 256;
// The elements link their packets into a table's first slots.
constexpr std::size_t kFrontSlots = 4;

// A camera's build table as it stood before an element was drawn.
class FrontSlots {
public:
  FrontSlots(Core &core, std::uint32_t camera)
      : table_(core.mem_r32(camera + kCameraBuildTable)), length_(core.mem_r16(camera + kCameraTableLength)),
        slots_(core, table_, std::min<std::size_t>(length_, kFrontSlots)) {
  }

  [[nodiscard]] std::vector<std::uint32_t> linkedSince(Core &core) const {
    return slots_.linkedSince(core);
  }

  [[nodiscard]] std::uint32_t root(Core &core) const {
    return orderingTableRoot(core, table_, length_);
  }

private:
  std::uint32_t table_;
  std::uint32_t length_;
  psx::present::HudSlots slots_;
};

void move(Core &core, std::uint32_t root, const std::vector<std::uint32_t> &packets, int dx) {
  for (const std::uint32_t packet : packets) {
    core.hostPackets.moveX(core, root, packet, dx);
  }
}

// The element the guest function at `Address` draws, into the HUD camera's table or the main camera's.
template <std::uint32_t Address> void drawElement(Core *host) {
  Core &core = *host;
  constexpr bool kTopLeft = Address == kHudDrawHealthAddress || Address == kHudDrawBatteryAddress;
  const psx::present::HorizontalMargins edges =
      psx::present::hudMargins(core, kTopLeft ? psx::present::HudRow::Top : psx::present::HudRow::Other);
  const std::array<FrontSlots, 2> tables{FrontSlots(core, core.mem_r32(kHudCameraPointerAddress)),
                                         FrontSlots(core, core.mem_r32(kCameraPointerAddress))};
  psx::cpu::callOriginalToReturn(core, Address, psx::cpu::ExecutionBudget::currentTurn(core), "C-12 HUD element");
  if (edges.total() == 0) {
    return;
  }
  const std::array<std::vector<std::uint32_t>, 2> packets{tables[0].linkedSince(core), tables[1].linkedSince(core)};
  psx::present::HudColumns columns;
  for (const std::vector<std::uint32_t> &linked : packets) {
    for (const std::uint32_t packet : linked) {
      columns.include(core, packet);
    }
  }
  const int dx = columns.towardEdge(edges, kCentreColumn);
  for (std::size_t table = 0; dx != 0 && table < tables.size(); ++table) {
    move(core, tables[table].root(core), packets[table], dx);
  }
}

// The guest switches weapons here, so the player's direct choice is made here too; an in-between puts back what it
// changes, so the press is left for the real frame.
void drawWeapon(Core *host) {
  if (!drawReplay(*host).frame().replaying()) {
    weaponChoice(*host).tick(*host);
  }
  drawElement<kHudDrawWeaponAddress>(host);
}

// The panel's frame is in the HUD camera's table and its text in the text camera's, whose drawing area is the panel's
// inside. The text moves with the frame and is drawn in the area's rows across the whole buffer, which the margins
// need.
void drawTargetPanel(Core *host) {
  Core &core = *host;
  if (TargetMarks::panelHidden(core)) {
    return;
  }
  const psx::present::HorizontalMargins edges = psx::present::hudMargins(core);
  const std::uint32_t textCamera = core.mem_r32(kHudTextCameraPointerAddress);
  const FrontSlots frame(core, core.mem_r32(kHudCameraPointerAddress));
  const FrontSlots text(core, textCamera);
  psx::cpu::callOriginalToReturn(
      core, kVisorDrawTargetPanelAddress, psx::cpu::ExecutionBudget::currentTurn(core), "C-12 target panel");
  if (edges.total() == 0) {
    return;
  }
  const std::vector<std::uint32_t> framePackets = frame.linkedSince(core);
  psx::present::HudColumns columns;
  for (const std::uint32_t packet : framePackets) {
    columns.include(core, packet);
  }
  const int dx = columns.towardEdge(edges, kCentreColumn);
  if (framePackets.empty() || dx == 0) {
    return;
  }
  move(core, frame.root(core), framePackets, dx);
  move(core, text.root(core), text.linkedSince(core), dx);
  core.hostPackets.moveX(core,
                         text.root(core),
                         textCamera + kCameraDrawEnvironment +
                             core.mem_r32(kBufferParityAddress) * kCameraDrawEnvironmentStride,
                         dx);
}

template <std::uint32_t Address> void installElement(Game &game) {
  psx::cpu::installNativeOverride(game.core, Address, "c12::HudAnchor", drawElement<Address>);
}

} // namespace

void installHudAnchor(Game &game) {
  installElement<kHudDrawHealthAddress>(game);
  installElement<kHudDrawBatteryAddress>(game);
  installElement<kHudDrawWideGaugeAddress>(game);
  installElement<kHudDrawGaugeAddress>(game);
  psx::cpu::installNativeOverride(game.core, kHudDrawWeaponAddress, "c12::HudAnchor weapon", drawWeapon);
  installElement<kHudDrawTimerAddress>(game);
  installElement<kHudDrawLogoAddress>(game);
  psx::cpu::installNativeOverride(
      game.core, kVisorDrawTargetPanelAddress, "c12::HudAnchor target panel", drawTargetPanel);
  lucent::info("c12-wide", "installed the HUD's side anchors");
}

} // namespace c12
