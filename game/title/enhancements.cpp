#include "title/enhancements.h"

#include "enhancement_gate.h"
#include "title/game_options.h"

#include <lucent/log.h>

#include <array>
#include <vector>

namespace c12 {
namespace {

psx::config::Var<bool> cvWidescreen("PSXPORT_C12_WIDESCREEN", true, psx::config::kSaved);

psx::config::Var<long> cvViewDistance("PSXPORT_C12_VIEW_DISTANCE", 1, psx::config::kSaved);
psx::config::Var<long> cvRightStickCamera("PSXPORT_C12_RIGHT_STICK_CAMERA", 1, psx::config::kSaved);
psx::config::Var<bool> cvAutosave("PSXPORT_C12_AUTOSAVE", true, psx::config::kSaved);
psx::config::Var<long> cvShooterMode("PSXPORT_C12_SHOOTER_MODE", 0, psx::config::kSaved);
psx::config::Var<long> cvClearVisor("PSXPORT_C12_CLEAR_VISOR", 0, psx::config::kSaved);
const psx::config::Registration kRegistration{
    cvWidescreen, cvViewDistance, cvRightStickCamera, cvAutosave, cvShooterMode, cvClearVisor};

const std::array<const char *, 2> kOffOn{"Off", "On"};

// The game's own distance, twice it, and four times it, where the first mission's street ends.
constexpr std::array<const char *, 3> kViewDistances{"Vanilla", "Far", "Farthest"};
constexpr std::array<long, 3> kViewDistancePercent{0, 100, 300};
constexpr psx::config::SteppedRange kViewDistanceRange{.min = 0, .max = 2, .step = 1};

const std::array<psx::game::TitleIntSetting, 4> kPortSettings{{
    {.id = "draw_distance",
     .label = "Draw distance",
     .unit = "",
     .var = &cvViewDistance,
     .range = kViewDistanceRange,
     .labels = kViewDistances},
    {.id = "right_stick_camera",
     .label = "Right-stick camera",
     .unit = "",
     .var = &cvRightStickCamera,
     .range = {.min = 0, .max = 1, .step = 1},
     .labels = kOffOn},
    {.id = "shooter_mode",
     .label = "Third-person shooter",
     .unit = "",
     .var = &cvShooterMode,
     .range = {.min = 0, .max = 1, .step = 1},
     .labels = kOffOn},
    {.id = "clear_visor",
     .label = "Clear visor",
     .unit = "",
     .var = &cvClearVisor,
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

bool shooterModeOn() {
  return psx::config::enh_int(cvShooterMode) != 0;
}

bool clearVisorOn() {
  return psx::config::enh_int(cvClearVisor) != 0;
}

psx::game::DrawDistance currentDrawDistance() {
  return psx::game::DrawDistance(kViewDistancePercent.at(
      static_cast<std::size_t>(kViewDistanceRange.clamp(psx::config::enh_int(cvViewDistance)))));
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
