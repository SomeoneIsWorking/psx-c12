#pragma once

#include "config_var.h"
#include "draw_distance.h"
#include "title_settings.h"

#include <span>

namespace c12 {

// pc_enh knobs; read them through psx::config::enh / enh_int so comparison runs suppress them.
psx::config::Var<bool> &widescreenCvar(); // PSXPORT_C12_WIDESCREEN

// PSXPORT_C12_AUTOSAVE: the chapter save prompt saves into the autosave copies without asking; off in a comparison run.
bool autosaveOn();

// PSXPORT_C12_RIGHT_STICK_CAMERA, 1 when the pad is an analog DualShock whose right stick orbits the follow camera; 0
// in a comparison run.
bool rightStickCameraOn();

// PSXPORT_C12_SHOOTER_MODE, the camera and controls of a third-person shooter (game/shooter); off in a comparison run.
bool shooterModeOn();

// PSXPORT_C12_CLEAR_VISOR, the visor without its frame, tint and scan lines (plan 0033); off in a comparison run.
bool clearVisorOn();

// PSXPORT_C12_VIEW_DISTANCE as the increase it stands for; the retail distance in a comparison run.
psx::game::DrawDistance currentDrawDistance();

// C-12's own defaults for psxport's picture settings; the player's saved choice and the environment outrank them.
// Before the Game reads its settings.
void applyPictureDefaults();

// The integer settings the title offers in the settings menu.
std::span<const psx::game::TitleIntSetting> titleIntSettings();

} // namespace c12
