#include "widescreen/canvas_widening.h"

#include "core.h"
#include "game.h"
#include "guest_widescreen_projection.h"

namespace c12 {

CanvasWidths canvasWidths(const Core &core) {
  const psx::present::GuestProjectionPlan &plan = core.game->guestDisplay.plan();
  return {plan.nativeExtent.width, plan.presentationExtent.width};
}

std::int32_t widenedHalfWidth(std::int32_t retailHalfWidth, const CanvasWidths &canvas) {
  if (canvas.native <= 0 || canvas.presentation <= canvas.native) {
    return retailHalfWidth;
  }
  const std::int64_t scaled = static_cast<std::int64_t>(retailHalfWidth) * canvas.presentation;
  return static_cast<std::int32_t>((scaled + canvas.native - 1) / canvas.native);
}

std::int32_t widenedWindowMargin(std::int32_t windowWidth, const CanvasWidths &canvas) {
  const std::int32_t half = windowWidth / 2;
  return widenedHalfWidth(half, canvas) - half;
}

} // namespace c12
