// game_options.h - the game's own sound and brightness options as settings of the port's menu (docs/plans/0010). The
// player's settings file owns them, and the game's values follow it whatever a loaded save put there.
#pragma once

#include "title_settings.h"

#include <array>

class Core;

namespace c12 {

// PSXPORT_C12_MUSIC, _SPEECH and _EFFECTS (percent), _SPEAKERS (0 stereo, 1 mono) and _BRIGHTNESS.
std::array<psx::game::TitleIntSetting, 5> gameOptionSettings();

// At a frame start, before the guest turn: gives the game each option where its own differs.
void followGameOptions(Core &core);

} // namespace c12
