// view_frustum.h — the corner rays of the world view frustum (guest FUN_800660D8) widened with the canvas.
//
// The corners feed the guest's visible-cell walk (FUN_80066234) and its ground-plane footprint
// (FUN_800684C0); evidence in docs/re-frontier.md (world.frustum).

#pragma once

#include <cstdint>

class Core;
class Game;

namespace c12 {

// Retail half extent of the frustum at the projection plane: a 320x240 window.
inline constexpr std::int32_t kRetailFrustumHalfWidth = 0xA0;
inline constexpr std::int32_t kRetailFrustumHalfHeight = 0x78;

// Replaces the guest's corner builder; at a 4:3 plan it computes exactly what the guest body does.
void installViewFrustumOverride(Game &game);

void rebuildViewFrustumCorners(Core *core);

} // namespace c12
