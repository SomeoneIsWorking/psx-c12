// stage_autosave.h — the chapter save prompt as an autosave, the title menu's CONTINUE on the newest save, and every
// card save the player makes kept with it, as psxport CardAutosave host copies.
#pragma once

#include "frontend/text_slot.h"

#include <cstdint>
#include <set>

class Core;
class Game;

namespace c12 {

// Retail: before a chapter's first mission Mission_Load asks to save (Mission_SavePrompt); Yes opens the card screen,
// which builds the save (Save_BuildImage) and writes it to a block the player picks. Save terminals in the missions
// open the same screen. LOAD GAME reads a block back, restores the state and enters scene state 7.
//
// Here the prompt is replaced: the same Save_BuildImage runs into its own file buffer and the image becomes the newest
// host copy, the card untouched. A save terminal does the same when the player walks up to it, once until he has left
// it; its action button still opens the screen. A card save the player writes is kept the same way, without the icon.
// With a copy held, the title menu gains a selected CONTINUE that puts the copy's state where a card load puts it and
// leaves the front end the way that load does.
class StageAutosave {
public:
  static void registerOverrides(Game &game);
  // At a frame start, before the guest turn.
  void frameStart(Core &core);

private:
  static void savePrompt(Core *core);
  static void cardSyncResult(Core *core);
  static void terminalUpdate(Core *core);
  static bool keepSave(Core &core, std::uint32_t point);
  void touchTerminal(Core &core, std::uint32_t terminal);
  void syncPromptOverride(Core &core);
  void offerContinue(Core &core);
  void continueNewest(Core &core);

  bool promptReplaced_ = false;
  // The terminals the player has been away from since they last saved, by object address.
  std::set<std::uint32_t> armedTerminals_;
  // CONTINUE's label, in a text table slot no front-end text fills.
  TextSlot continueLabel_{0x12Du};
};

} // namespace c12
