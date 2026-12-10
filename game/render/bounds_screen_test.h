// bounds_screen_test.h — the bounding box and sphere screen tests every object, actor and effect draw is culled by,
// widened with the canvas.
//
// Evidence in docs/re-frontier.md (world.bounds-screen-test).

#pragma once

class Core;
class Game;

namespace c12 {

// Runs each guest test against the camera's screen grown by the canvas margins on both sides; at 4:3 the guest body
// runs untouched.
void installBoundsScreenTestOverrides(Game &game);

void boxScreenTest(Core *core);
void sphereScreenTest(Core *core);

} // namespace c12
