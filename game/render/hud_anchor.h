// hud_anchor.h — the HUD at the sides of the drawn picture.
//
// The game places its HUD in the 512-wide buffer. Under a widening each element drawn wholly on one side of the centre
// (the health and battery gauges, the weapon and its ammunition, the target gauges, the timer, the logo and the visor's
// information panel) moves as one piece to the drawn picture's edge on that side, through the host packets of the table
// it is linked in; an element across the centre stays. The crosshair, the messages and the menus are not owned here.
// Evidence in c12-decomp docs/re-frontier.md (present.hud).
#pragma once

class Game;

namespace c12 {

void installHudAnchor(Game &game);

} // namespace c12
