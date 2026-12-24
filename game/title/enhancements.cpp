#include "title/enhancements.h"

#include "enhancement_gate.h"
#include "title/game_options.h"

#include <lucent/log.h>

#include <array>
#include <vector>

namespace c12 {
namespace {

psx::config::Var<bool> cvWidescreen("PSXPORT_C12_WIDESCREEN", true, psx::config::kSaved);

psx::config::Var<long> cvDrawDistance("PSXPORT_C12_DRAW_DISTANCE", kDrawDistanceDefaultPercent, psx::config::kSaved);
psx::config::Var<long> cvRightStickCamera("PSXPORT_C12_RIGHT_STICK_CAMERA", 1, psx::config::kSaved);
psx::config::Var<bool> cvAutosave("PSXPORT_C12_AUTOSAVE", true, psx::config::kSaved);
const psx::config::Registration kRegistration{cvWidescreen, cvDrawDistance, cvRightStickCamera, cvAutosave};

const std::array<const char *, 2> kOffOn{"Off", "On"};

const std::array<psx::game::TitleIntSetting, 2> kPortSettings{{
    {"draw_distance", "Draw distance", "%", &cvDrawDistance, psx::game::kDrawDistanceRange},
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

void applyPictureDefaults() {
  // Affine texturing bends the long ground quads (issue 0016).
  lucent::cvar::VarBase *const perspective = lucent::cvar::find("perspective");
  if (perspective == nullptr || !perspective->apply("true", psx::config::Layer::Default)) {
    lucent::error("c12", "the perspective setting did not take its default");
  }
}

std::span<const psx::game::TitleIntSetting> titleIntSettings() {
  static const std::vector<psx::game::TitleIntSetting> settings = [] {
    std::vector<psx::game::TitleIntSetting> all(kPortSettings.begin(), kPortSettings.end());
    const auto own = gameOptionSettings();
    all.insert(all.end(), own.begin(), own.end());
    return all;
  }();
  return settings;
}

} // namespace c12
