#include "render/world_depth.h"

#include "core.h"
#include "depth_test.h"
#include "facts/title_facts.h"
#include "game.h"
#include "gte.h"
#include "native_dispatch.h"
#include "runtime/session.h"

#include <optional>

namespace c12 {

namespace {

constexpr std::uint32_t kA0 = 4;
constexpr std::uint32_t kA1 = 5;

// The view units one slot of the main camera's table spans (its shift is 3 in every mission).
constexpr float kSlotViewUnits = 8.0f;

// Model_Draw(instance, camera). Its polygons name the instance, by which NearFade thins a character out.
void modelDraw(Core *host) {
  Core &core = *host;
  std::optional<psx::cpu::DepthUnit> unit;
  if (core.r[kA1] != core.mem_r32(kCameraPointerAddress)) {
    unit.emplace(core.gte(), 0.0f);
  } else if (shooterMode(core).nearFade().fades(core.r[kA0])) {
    unit.emplace(core.gte(), 1.0f, 0.0f, core.r[kA0]);
  }
  psx::cpu::callOriginalToReturn(
      core, kModelDrawAddress, psx::cpu::ExecutionBudget::currentTurn(core), "c12 model draw");
}

} // namespace

void installWorldDepth(Game &game) {
  psx::cpu::installNativeOverride(game.core, kModelDrawAddress, "c12::modelDraw", modelDraw);
  for (const std::uint32_t function : {kWorldMeshPassAddress, kModelFacesAddress}) {
    game.core.depthTest.mark(function, psx::present::DepthOrder::Polygon, kSlotViewUnits);
  }
}

} // namespace c12
