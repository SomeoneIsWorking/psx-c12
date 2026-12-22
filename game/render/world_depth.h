// world_depth.h — which of the main camera's draws test each other by depth, beside the ordering table's own order.
#pragma once

class Game;

namespace c12 {

// Terrain polygons and model faces are each sorted into one slot by one depth, so a large ground polygon covers the
// platform above it, and a floor covers the feet on it, for as long as its sort depth is the nearer one. Both draws
// name their depth per vertex, so psxport's depth test decides between them; the sky, shadows, decals, effects and
// 2D keep the table's order. A model another camera draws (a menu's) has no depth in the main camera's units and
// keeps it too.
void installWorldDepth(Game &game);

} // namespace c12
