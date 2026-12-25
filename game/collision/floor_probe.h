// floor_probe.h — the height a floor made of an object's box answers. Floor_Find sends a vertical ray 12000 units long
// through the objects' boxes, and Bounds_BoxRay places the hit in 4096ths of it: steps of three units counted from the
// asking object's own height. So a walkway, a lift or a bridge had a floor that moved with whoever stood on it, and he
// sank and was put back for ever (issue 0021).
#pragma once

class Game;

namespace c12 {

void installFloorProbe(Game &game);

} // namespace c12
