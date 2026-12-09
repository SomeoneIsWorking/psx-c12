#include "title/enhancements.h"

#include "enhancement_gate.h"

#include <array>

namespace c12 {
namespace {

psx::config::Var<bool> cvWidescreen("PSXPORT_C12_WIDESCREEN", true, psx::config::kSaved);

psx::config::Var<long> cvDrawDistance("PSXPORT_C12_DRAW_DISTANCE", kDrawDistanceDefaultPercent, psx::config::kSaved);
psx::config::Var<long> cvRightStickCamera("PSXPORT_C12_RIGHT_STICK_CAMERA", 0, psx::config::kSaved);
psx::config::Var<bool> cvAutosave("PSXPORT_C12_AUTOSAVE", true, psx::config::kSaved);
const psx::config::Registration kRegistration{cvWidescreen, cvDrawDistance, cvRightStickCamera, cvAutosave};

const std::array<const char *, 2> kOffOn{"Off", "On"};

const std::array<psx::game::TitleIntSetting, 2> kTitleIntSettings{{
    {"draw_distance", "Draw Distance", "%", &cvDrawDistance, psx::game::kDrawDistanceRange},
    {.id = "right_stick_camera",
     .label = "Right-stick camera",
     .unit = "",
     .var = &cvRightStickCamera,
     .range = {.min = 0, .max = 1, .step = 1},
     .labels = kOffOn},
}};

} // namespace

psx::config::Var<bool> &widescreenCvar() {
  return cvWidescreen;
}

bool autosaveOn() {
  return psx::config::enh(cvAutosave);
}

bool rightStickCameraOn() {
  return psx::config::enh_int(cvRightStickCamera) != 0;
}

psx::game::DrawDistance currentDrawDistance() {
  return psx::game::DrawDistance(psx::config::enh_int(cvDrawDistance));
}

std::span<const psx::game::TitleIntSetting> titleIntSettings() {
  return kTitleIntSettings;
}

} // namespace c12
