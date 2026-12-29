// look_input.h — how far the player turns the shooter's view in a tick: the right stick and the mouse, added together.
#pragma once

#include "camera/view_matrix.h"

class Core;

namespace c12 {

class LookInput {
public:
  // `aiming`: 0 to 1, how far the closer aim is in; it turns slower. `onEnemy`: the stick, which steers coarser than a
  // mouse, turns slower while an enemy stands under the crosshair.
  ViewAngles turn(Core &core, double aiming, bool onEnemy);
  void rest();

private:
  ViewAngles stick_; // the stick's rate, in angle units a tick
};

} // namespace c12
