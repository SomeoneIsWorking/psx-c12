#include "title/enhancements.h"

#include "enhancement_gate.h"

#include <array>

namespace c12 {
namespace {

psx::config::Var<bool> cvWidescreen("PSXPORT_C12_WIDESCREEN", true, psx::config::kSaved);

psx::config::Var<long> cvDrawDistance("PSXPORT_C12_DRAW_DISTANCE", kDrawDistanceDefaultPercent, psx::config::kSaved);
const psx::config::Registration kRegistration{cvWidescreen, cvDrawDistance};

const std::array<psx::game::TitleIntSetting, 1> kTitleIntSettings{{
    {"draw_distance", "Draw Distance", "%", &cvDrawDistance, psx::game::kDrawDistanceRange},
}};

} // namespace

psx::config::Var<bool> &widescreenCvar() {
  return cvWidescreen;
}

psx::game::DrawDistance currentDrawDistance() {
  return psx::game::DrawDistance(psx::config::enh_int(cvDrawDistance));
}

std::span<const psx::game::TitleIntSetting> titleIntSettings() {
  return kTitleIntSettings;
}

} // namespace c12
