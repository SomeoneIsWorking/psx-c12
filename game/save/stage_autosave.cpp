#include "save/stage_autosave.h"

#include "facts/title_facts.h"
#include "runtime/session.h"
#include "save/save_file.h"
#include "title/enhancements.h"

#include "core.h"
#include "game.h"
#include "guest_call.h"
#include "native_dispatch.h"

#include <lucent/log.h>

#include <cstdlib>
#include <optional>
#include <string_view>
#include <vector>

namespace c12 {
namespace {

constexpr std::string_view kOwner = "c12::StageAutosave";
// The card screen names its files from the product code at 0x800BE104 and a block number; a copy is kept under it.
constexpr const char *kCopyName = "BASCUS-94666";
// CONTINUE's next state, one the front end has no case for, so it idles until the frame start takes it.
constexpr std::uint32_t kFrontEndStateContinue = 10u;
constexpr std::string_view kContinueLabel = "CONTINUE";
// The label lives in the menu's unused ninth and tenth items.
constexpr std::uint32_t kContinueLabelItem = 8u;
// A terminal saves again once the player has been twice its trigger's 200 units away: standing on it, crossing its edge
// or coming back from a save made there keeps the backups.
constexpr std::int64_t kTerminalRearmDistance = 400;

// The newest copy when it is whole.
std::optional<std::vector<std::uint8_t>> newestSave(Core &core) {
  std::optional<std::vector<std::uint8_t>> bytes = core.game->cardAutosave.newestBytes();
  if (bytes && !saveIntact(*bytes)) {
    lucent::warn("c12-autosave", "the newest copy fails its checksums");
    return std::nullopt;
  }
  return bytes;
}

} // namespace

void StageAutosave::registerOverrides(Game &game) {
  psx::cpu::installNativeOverride(
      game.core, kCardSyncResultAddress, "c12::StageAutosave::cardSyncResult", cardSyncResult);
  psx::cpu::installNativeOverride(
      game.core, kSaveTerminalUpdateAddress, "c12::StageAutosave::terminalUpdate", terminalUpdate);
  game.cardAutosave.setHostOnly(true);
}

void StageAutosave::frameStart(Core &core) {
  if (core.mem_r32(kSceneStateAddress) != kSceneStateRunning) {
    armedTerminals_.clear();
  }
  syncPromptOverride(core);
  offerContinue(core);
}

void StageAutosave::syncPromptOverride(Core &core) {
  const bool replace = autosaveOn();
  if (replace == promptReplaced_) {
    return;
  }
  if (replace) {
    psx::cpu::installNativeOverride(core, kSavePromptAddress, "c12::StageAutosave::savePrompt", savePrompt);
  } else if (!psx::cpu::removeNativeOverride(core, kSavePromptAddress)) {
    return;
  }
  promptReplaced_ = replace;
}

// The save the card screen would write for `point`, kept as the newest copy; the guest's save routine reads from
// g_SavePromptActive whether it is a mission's start or where the player stands.
bool StageAutosave::keepSave(Core &core, std::uint32_t point) {
  core.mem_w32(kSavePromptPointAddress, point);
  const std::uint32_t context =
      psx::cpu::callGuestNowResult(core, kOwner, kHeapAllocAddress, kSaveContextBytes, kSaveContextNameAddress);
  if (context == 0u) {
    lucent::error("c12-autosave", "no heap for the save context; not saved");
    return false;
  }
  for (std::uint32_t offset = 0; offset < kSaveContextBuffers; offset += 4u) {
    core.mem_w32(context + offset, 0u);
  }
  core.mem_w32(kSaveContextAddress, context);
  const std::vector<std::uint8_t> image = buildSave(core);
  psx::cpu::callGuestNow(core, kOwner, kSaveFreeBuffersAddress);
  psx::cpu::callGuestNow(core, kOwner, kHeapFreeAddress, context);
  core.mem_w32(kSaveContextAddress, 0u);
  return core.game->cardAutosave.keptBytes(kCopyName, image);
}

// Mission_SavePrompt(point): the save Yes would build, kept as the newest copy without asking.
void StageAutosave::savePrompt(Core *host) {
  Core &core = *host;
  const std::uint32_t link = core.r[31];
  const std::uint32_t point = core.r[4] & 0xFFFFu;
  if (core.mem_r32(kSaveContextAddress) != 0u) {
    lucent::error("c12-autosave", "a card screen is open at the chapter save; not saved");
    core.r[31] = link;
    return;
  }
  core.mem_w32(kSavePromptActiveAddress, 1u);
  if (keepSave(core, point)) {
    lucent::info("c12-autosave", "chapter save point {} kept, mission {}", point, core.mem_r32(kMissionIndexAddress));
  }
  core.mem_w32(kSavePromptActiveAddress, 0u);
  core.r[31] = link;
}

// SaveTerminal_Update(): the guest's own first, whose action button still opens the card screen. An in-between saves
// nothing.
void StageAutosave::terminalUpdate(Core *host) {
  Core &core = *host;
  const std::uint32_t link = core.r[31];
  const std::uint32_t terminal = core.mem_r32(kCurrentObjectAddress);
  if (!psx::cpu::callOriginalOrPropagate(core, kSaveTerminalUpdateAddress)) {
    return;
  }
  if (autosaveOn() && !drawReplay(core).frame().replaying()) {
    stageAutosave(core).touchTerminal(core, terminal);
  }
  core.r[31] = link;
}

void StageAutosave::touchTerminal(Core &core, std::uint32_t terminal) {
  const std::uint32_t player = core.mem_r32(kPlayerPointerAddress);
  if (player == 0u) {
    return;
  }
  const auto apart = [&](std::uint32_t axis) {
    const std::uint32_t word = kObjectTransform + kMatrixTranslation + axis * 4u;
    return static_cast<std::int64_t>(
        static_cast<std::int32_t>(core.mem_r32(player + word) - core.mem_r32(terminal + word)));
  };
  const bool away = apart(0) * apart(0) + apart(2) * apart(2) > kTerminalRearmDistance * kTerminalRearmDistance ||
                    std::abs(apart(1)) > kTerminalRearmDistance;
  lucent::debug("c12-autosave",
                "terminal 0x{:x}: player {} {} {} away, trigger 0x{:x}, armed {}",
                terminal,
                apart(0),
                apart(1),
                apart(2),
                core.mem_r32(core.mem_r32(terminal + kObjectState) + kTerminalTriggerFlags),
                armedTerminals_.contains(terminal));
  if (away) {
    armedTerminals_.insert(terminal);
    return;
  }
  // The trigger is the one the action button would use now: the guest offers none while the player cannot act.
  const std::uint32_t state = core.mem_r32(terminal + kObjectState);
  if ((core.mem_r32(state + kTerminalTriggerFlags) & kTriggerOffered) == 0u || !armedTerminals_.contains(terminal) ||
      core.mem_r32(kSaveContextAddress) != 0u || core.mem_r32(state + kTerminalOpens) != 0u) {
    return;
  }
  armedTerminals_.erase(terminal);
  const std::uint32_t point = core.mem_r32(core.mem_r32(terminal + kObjectRecord) + kTerminalRecordPoint);
  if (keepSave(core, point)) {
    lucent::info("c12-autosave", "save terminal {} kept, mission {}", point, core.mem_r32(kMissionIndexAddress));
  }
}

// Card_SyncResult(func, result): a finished write of the player's save is kept as the newest copy too.
void StageAutosave::cardSyncResult(Core *host) {
  Core &core = *host;
  const std::uint32_t link = core.r[31];
  const std::uint32_t func = core.r[4];
  const std::uint32_t result = core.r[5];
  psx::cpu::callOriginalToReturn(
      core, kCardSyncResultAddress, psx::cpu::ExecutionBudget::currentTurn(core), "C-12 card sync result");
  core.r[31] = link;
  const std::uint32_t context = core.mem_r32(kSaveContextAddress);
  if (func != kCardFuncWriteFile || result != 0u || context == 0u) {
    return;
  }
  const std::uint32_t buffer = core.mem_r32(context + kSaveContextWriteBuffer);
  if (buffer != 0u && core.game->cardAutosave.keptBytes(kCopyName, readGuest(core, buffer, kSaveFileBytes), false)) {
    lucent::info("c12-autosave", "the player's card save kept");
  }
}

void StageAutosave::offerContinue(Core &core) {
  if (core.mem_r32(kSceneStateAddress) != kSceneStateFrontEnd) {
    continueLabel_.restore(core);
    return;
  }
  const std::uint32_t module = core.mem_r32(kModuleSlotAddress);
  if (core.pc != module + kFrontEndFrameVSyncReturn) {
    return;
  }
  if (core.mem_r32(module + kFrontEndState) == kFrontEndStateContinue) {
    continueNewest(core);
    return;
  }
  const std::uint32_t menu = module + kFrontEndMainMenu;
  const std::uint32_t label = menu + kMenuItems + kContinueLabelItem * kMenuItemStride;
  if (core.mem_r32(menu + kMenuCount) == kRetailMainMenuCount && core.mem_r32(menu + kMenuItems) == kLoadGameText) {
    if (!newestSave(core)) {
      return;
    }
    if (!continueLabel_.show(core, label, kContinueLabel)) {
      lucent::error("c12-autosave", "no text slot is empty; no CONTINUE");
      return;
    }
    for (std::uint32_t i = kRetailMainMenuCount * kMenuItemStride; i-- > 0;) {
      core.mem_w8(menu + kMenuItems + kMenuItemStride + i, core.mem_r8(menu + kMenuItems + i));
    }
    core.mem_w32(menu + kMenuItems, continueLabel_.id());
    core.mem_w32(menu + kMenuItems + kMenuItemNext, kFrontEndStateContinue);
    core.mem_w32(menu + kMenuItems + kMenuItemEnabled, 1u);
    core.mem_w32(menu + kMenuCount, kRetailMainMenuCount + 1u);
    core.mem_w32(menu, 0u);
    lucent::info("c12-autosave", "the title menu opens on CONTINUE");
  }
  if (core.mem_r32(menu + kMenuItems) == continueLabel_.id() && continueLabel_.show(core, label, kContinueLabel)) {
    core.mem_w32(menu + kMenuItems, continueLabel_.id());
  }
}

// CONTINUE: the newest copy's state where a card load leaves it, then the load's own exit (0x8005AAD8).
void StageAutosave::continueNewest(Core &core) {
  const std::uint32_t module = core.mem_r32(kModuleSlotAddress);
  const std::optional<std::vector<std::uint8_t>> save = newestSave(core);
  if (!save) {
    core.mem_w32(module + kFrontEndState, kFrontEndStateMenu);
    return;
  }
  restoreSaveState(core, *save);
  core.mem_w32(module + kFrontEndState, kFrontEndStateLoadGame);
  core.mem_w32(kSceneStateAddress, kSceneStateLoadedGame);
  core.mem_w32(kLeaveRequestAddress, kLeaveLoadedGame);
  lucent::info("c12-autosave", "CONTINUE loads the newest copy, mission {}", saveMission(*save));
}

} // namespace c12
