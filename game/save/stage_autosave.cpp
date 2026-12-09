#include "save/stage_autosave.h"

#include "facts/title_facts.h"
#include "title/enhancements.h"

#include "core.h"
#include "game.h"
#include "guest_call.h"
#include "native_dispatch.h"

#include <lucent/log.h>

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
// A text table slot no front-end text fills; it holds CONTINUE's label only while the front end runs.
constexpr std::uint32_t kContinueTextSlot = 0x12Du;
constexpr std::string_view kContinueLabel = "CONTINUE";
// The label lives in the menu's unused ninth and tenth items.
constexpr std::uint32_t kContinueLabelItem = 8u;

std::uint32_t byteSum(const std::vector<std::uint8_t> &bytes, std::uint32_t first, std::uint32_t count) {
  std::uint32_t sum = 0;
  for (std::uint32_t i = first; i < first + count; ++i) {
    sum += bytes[i];
  }
  return sum;
}

std::uint32_t word(const std::vector<std::uint8_t> &bytes, std::uint32_t offset) {
  return bytes[offset] | (bytes[offset + 1] << 8) | (bytes[offset + 2] << 16) |
         (static_cast<std::uint32_t>(bytes[offset + 3]) << 24);
}

// The newest copy when both its checksums hold, as the card load checks them (0x8005B678, 0x8005B6DC).
std::optional<std::vector<std::uint8_t>> newestSave(Core &core) {
  std::optional<std::vector<std::uint8_t>> bytes = core.game->cardAutosave.newestBytes();
  if (!bytes || bytes->size() < kSaveHeaderBytes + kSaveStateBytes) {
    return std::nullopt;
  }
  if (byteSum(*bytes, 0, kSaveHeaderSumBytes) != word(*bytes, kSaveHeaderSumBytes) ||
      byteSum(*bytes, kSaveHeaderBytes + 4u, kSaveStateBytes - 4u) != word(*bytes, kSaveHeaderBytes)) {
    lucent::warn("c12-autosave", "the newest copy fails its checksums");
    return std::nullopt;
  }
  return bytes;
}

std::vector<std::uint8_t> readGuest(Core &core, std::uint32_t address, std::uint32_t count) {
  std::vector<std::uint8_t> bytes(count);
  for (std::uint32_t i = 0; i < count; ++i) {
    bytes[i] = core.mem_r8(address + i);
  }
  return bytes;
}

} // namespace

void StageAutosave::registerOverrides(Game &game) {
  psx::cpu::installNativeOverride(game.core, kCardSyncResultAddress, "c12::StageAutosave::cardSyncResult",
                                  cardSyncResult);
  game.cardAutosave.setHostOnly(true);
}

void StageAutosave::frameStart(Core &core) {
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
  core.mem_w32(kSavePromptPointAddress, point);
  const std::uint32_t context =
      psx::cpu::callGuestNowResult(core, kOwner, kHeapAllocAddress, kSaveContextBytes, kSaveContextNameAddress);
  if (context == 0u) {
    lucent::error("c12-autosave", "no heap for the save context; not saved");
  } else {
    for (std::uint32_t offset = 0; offset < kSaveContextBuffers; offset += 4u) {
      core.mem_w32(context + offset, 0u);
    }
    core.mem_w32(kSaveContextAddress, context);
    psx::cpu::callGuestNow(core, kOwner, kSaveBuildImageAddress);
    const std::vector<std::uint8_t> image =
        readGuest(core, core.mem_r32(context + kSaveContextFileBuffer), kSaveFileBytes);
    psx::cpu::callGuestNow(core, kOwner, kSaveFreeBuffersAddress);
    psx::cpu::callGuestNow(core, kOwner, kHeapFreeAddress, context);
    core.mem_w32(kSaveContextAddress, 0u);
    if (core.game->cardAutosave.keptBytes(kCopyName, image)) {
      lucent::info("c12-autosave", "chapter save point {} kept, mission {}", point, core.mem_r32(kMissionIndexAddress));
    }
  }
  core.mem_w32(kSavePromptActiveAddress, 0u);
  core.r[31] = link;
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
  const std::uint32_t labelSlot = kTextTableAddress + kContinueTextSlot * 4u;
  if (core.mem_r32(kSceneStateAddress) != kSceneStateFrontEnd) {
    if (continueLabel_ != 0u && core.mem_r32(labelSlot) == continueLabel_) {
      core.mem_w32(labelSlot, 0u);
    }
    continueLabel_ = 0u;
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
    if (core.mem_r32(labelSlot) != 0u) {
      lucent::error("c12-autosave", "text slot 0x{:x} is in use; no CONTINUE", kContinueTextSlot);
      return;
    }
    if (!newestSave(core)) {
      return;
    }
    for (std::uint32_t i = kRetailMainMenuCount * kMenuItemStride; i-- > 0;) {
      core.mem_w8(menu + kMenuItems + kMenuItemStride + i, core.mem_r8(menu + kMenuItems + i));
    }
    core.mem_w32(menu + kMenuItems, kContinueTextSlot);
    core.mem_w32(menu + kMenuItems + kMenuItemNext, kFrontEndStateContinue);
    core.mem_w32(menu + kMenuItems + kMenuItemEnabled, 1u);
    core.mem_w32(menu + kMenuCount, kRetailMainMenuCount + 1u);
    core.mem_w32(menu, 0u);
    for (std::uint32_t i = 0; i < kContinueLabel.size(); ++i) {
      core.mem_w8(label + i, static_cast<std::uint8_t>(kContinueLabel[i]));
    }
    core.mem_w8(label + static_cast<std::uint32_t>(kContinueLabel.size()), 0u);
    lucent::info("c12-autosave", "the title menu opens on CONTINUE");
  }
  // The front end reloads its text with the language; the label is put back each frame it shows.
  if (core.mem_r32(menu + kMenuItems) == kContinueTextSlot) {
    continueLabel_ = label;
    if (core.mem_r32(labelSlot) != label) {
      core.mem_w32(labelSlot, label);
    }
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
  for (std::uint32_t i = 0; i < kSaveStateBytes; ++i) {
    core.mem_w8(kSaveStateAddress + i, (*save)[kSaveHeaderBytes + i]);
  }
  core.mem_w32(module + kFrontEndState, kFrontEndStateLoadGame);
  core.mem_w32(kSceneStateAddress, kSceneStateLoadedGame);
  core.mem_w32(kLeaveRequestAddress, kLeaveLoadedGame);
  lucent::info("c12-autosave", "CONTINUE loads the newest copy, mission {}", word(*save, kSaveHeaderBytes + kSaveStateMission) & ~kSaveStateMissionStart);
}

} // namespace c12
