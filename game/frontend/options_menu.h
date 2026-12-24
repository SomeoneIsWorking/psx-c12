// options_menu.h - OPTIONS, on the title's menu and in the pause menu, opens the port's menu (assets/menu) over the
// screen it was chosen on (docs/plans/0010). The game's own controller, sound and screen pages are no longer opened.
#pragma once

#include "frontend/text_slot.h"

class Core;
class Game;

namespace c12 {

class OptionsMenu {
public:
  static void registerOverrides(Game &game);
  // At a frame start, before the guest turn.
  void frameStart(Core &core);

private:
  static void open(Core &core);
  static void titleMenu(Core &core);
  void pauseRows(Core &core);
  static void pauseViews(Core &core);
  static void pauseCursor(Core *core);

  TextSlot label_{0x12Eu}; // no game text fills it
};

} // namespace c12
