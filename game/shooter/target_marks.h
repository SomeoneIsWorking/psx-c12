// target_marks.h — the visor's cross, target marks and readout over the shoulder (plan 0034): the game's own HUD
// element, which picks what lies under the crosshair past Vaughan and draws it in the visor's way.
#pragma once

class Core;
class Game;

namespace c12 {

class TargetMarks {
public:
  static void registerOverrides(Game &game);

  // Before Hud_Draw: the element is open while the shooter mode has the view. The visor and a mounted gun open and
  // close it themselves.
  static void show(Core &core, bool wanted);
  // Over the shoulder the readout is there only with something to read.
  static bool panelHidden(Core &core);

private:
  static void drawOverride(Core *core);
  static void warningsOverride(Core *core);
};

} // namespace c12
