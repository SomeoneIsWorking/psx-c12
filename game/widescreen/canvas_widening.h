// canvas_widening.h — how much wider than native the presented picture is, and the retail extents that grow with it.
//
// One rule for every widened cull: a retail half width scales by presentation/native width, rounded up.

#pragma once

#include <cstdint>

class Core;

namespace c12 {

// Native and presented picture widths in guest columns.
struct CanvasWidths {
  std::int32_t native;
  std::int32_t presentation;
};

CanvasWidths canvasWidths(const Core &core);

// The retail half width scaled by how much wider than native the presented picture is, rounded up so a cull never
// undershoots the canvas. Equal widths return the retail value.
std::int32_t widenedHalfWidth(std::int32_t retailHalfWidth, const CanvasWidths &canvas);

// Columns the widened canvas adds on each side of a screen window `windowWidth` wide; zero when not wider.
std::int32_t widenedWindowMargin(std::int32_t windowWidth, const CanvasWidths &canvas);

} // namespace c12
