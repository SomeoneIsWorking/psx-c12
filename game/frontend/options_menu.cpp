#include "frontend/options_menu.h"

#include "facts/title_facts.h"

#include "core.h"
#include "game.h"
#include "guest_call.h"
#include "native_dispatch.h"

#include <lucent/log.h>

namespace c12 {
namespace {

// Rows of the pause menu as Pause_Cursor numbers them; OPTIONS takes the place of CONTROLLER.
constexpr std::uint32_t kResumeRow = 2u;
constexpr std::uint32_t kOptionsRow = 4u;
constexpr std::uint32_t kLastRetailRow = 6u;

// The page's entries: CONTROLLER's text dims without a DualShock, so OPTIONS stands in SOUND's.
constexpr std::uint32_t kBoxEntry = 2u;
constexpr std::uint32_t kFrameEntry = 3u;
constexpr std::uint32_t kControllerBox = 8u;
constexpr std::uint32_t kSoundBox = 10u;
constexpr std::uint32_t kSoundText = 11u;
constexpr std::uint32_t kScreenBox = 12u;
// "Use the d-pad to navigate" and "Press Start to resume", which name the PlayStation's buttons.
constexpr std::uint32_t kNavigateHelpBox = 16u;
constexpr std::uint32_t kResumeHelpBox = 18u;
constexpr std::uint32_t kPageEnd = 20u;
constexpr std::uint16_t kThirdRowTop = 0x71u;
constexpr std::uint16_t kThirdRowBottom = 0x7Eu;

constexpr std::uint32_t entry(std::uint32_t index) {
  return kPauseRowsAddress + index * kPageEntryStride;
}

} // namespace

void OptionsMenu::open(Core &core) {
  core.game->rml_overlay.setVisible(true);
  lucent::info("c12-options", "OPTIONS opens the port's menu");
}

// The title's menu has just taken OPTIONS as its next state: it stays the menu instead.
void OptionsMenu::titleMenu(Core &core) {
  const std::uint32_t module = core.mem_r32(kModuleSlotAddress);
  if (core.pc != module + kFrontEndFrameVSyncReturn || core.mem_r32(module + kFrontEndState) != kFrontEndStateOptions) {
    return;
  }
  core.mem_w32(module + kFrontEndState, kFrontEndStateMenu);
  open(core);
}

void OptionsMenu::pauseRows(Core &core) {
  // A hidden entry holds the row's text.
  if (!label_.show(core, entry(kControllerBox) + kPageEntryFirst, "Options") ||
      core.mem_r16(entry(kSoundText) + kPageEntryFirst) == label_.id()) {
    return;
  }
  core.mem_w16(entry(kBoxEntry) + kPageEntryBottom, kThirdRowBottom);
  core.mem_w16(entry(kFrameEntry) + kPageEntryBottom, kThirdRowBottom);
  core.mem_w16(entry(kSoundBox) + kPageEntryTop, kThirdRowTop);
  core.mem_w16(entry(kSoundBox) + kPageEntryBottom, kThirdRowBottom);
  core.mem_w16(entry(kSoundText) + kPageEntryFirst, static_cast<std::uint16_t>(label_.id()));
  for (const std::uint32_t box : {kControllerBox, kScreenBox, kNavigateHelpBox, kResumeHelpBox}) {
    core.mem_w32(entry(box), core.mem_r32(entry(box)) | kPageEntryHidden);
    core.mem_w32(entry(box + 1u), core.mem_r32(entry(box + 1u)) | kPageEntryHidden);
  }
}

// The pause menu is not drawn behind the port's.
void OptionsMenu::pauseViews(Core &core) {
  if (core.mem_r32(kPausePageAddress) != kPausePageMenu) {
    return;
  }
  const bool behind = core.game->rml_overlay.visible();
  struct View {
    std::uint32_t view;
    std::uint32_t page;
  };
  for (const auto &[view, page] :
       {View{kPausePanelViewAddress, kPausePanelAddress}, View{kPauseRowsViewAddress, kPauseRowsAddress}}) {
    const std::uint32_t object = core.mem_r32(view);
    if (object != 0u) {
      core.mem_w32(object + kPageViewList, behind ? entry(kPageEnd) : page);
    }
  }
}

void OptionsMenu::frameStart(Core &core) {
  const std::uint32_t scene = core.mem_r32(kSceneStateAddress);
  if (scene == kSceneStateFrontEnd) {
    titleMenu(core);
  } else if (scene == kSceneStateRunning) {
    pauseRows(core);
    pauseViews(core);
  }
}

void OptionsMenu::pauseCursor(Core *host) {
  Core &core = *host;
  const bool menu = core.r[5] == kResumeRow && core.r[6] == kLastRetailRow;
  if (menu) {
    core.r[6] = kOptionsRow;
  }
  if (!psx::cpu::callOriginalOrPropagate(core, core.active_native_address) || !menu || core.r[2] != kOptionsRow) {
    return;
  }
  core.r[2] = 0u;
  open(core);
}

void OptionsMenu::registerOverrides(Game &game) {
  psx::cpu::installNativeOverride(game.core, kPauseCursorAddress, "c12::OptionsMenu::pauseCursor", pauseCursor);
}

} // namespace c12
