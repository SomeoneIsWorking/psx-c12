// stage_autosave.h — the chapter save prompt as an autosave, the title menu's CONTINUE on the newest save, and every
// card save the player makes kept with it, as psxport CardAutosave host copies.
#pragma once

#include <cstdint>

class Core;
class Game;

namespace c12 {

// Retail: before a chapter's first mission Mission_Load asks to save (Mission_SavePrompt); Yes opens the card screen,
// which builds the save (Save_BuildImage) and writes it to a block the player picks. Save terminals in the missions
// open the same screen. LOAD GAME reads a block back, restores the state and enters scene state 7.
//
// Here the prompt is replaced: the same Save_BuildImage runs into its own file buffer and the image becomes the newest
// host copy, the card untouched. A card save the player writes is kept the same way, without the icon. With a copy
// held, the title menu gains a selected CONTINUE that puts the copy's state where a card load puts it and leaves the
// front end the way that load does.
class StageAutosave {
public:
  static void registerOverrides(Game &game);
  // At a frame start, before the guest turn.
  void frameStart(Core &core);

private:
  static void savePrompt(Core *core);
  static void cardSyncResult(Core *core);
  void syncPromptOverride(Core &core);
  void offerContinue(Core &core);
  void continueNewest(Core &core);

  bool promptReplaced_ = false;
  // The CONTINUE label's string and its text table slot while the front end shows it.
  std::uint32_t continueLabel_ = 0;
};

} // namespace c12
