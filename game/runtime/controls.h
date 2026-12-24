// controls.h — C-12's controls: keyboard and mouse, controller, and touch screen. docs/controls.md gives the reasons.
#pragma once

#include "key_layout.h"
#include "touch_layout.h"

#include <array>

namespace c12 {

// The actions no button of the pad has (WeaponChoice).
inline constexpr std::array<const char *, 6> kWeaponActions{
    "weapon_1", "weapon_2", "weapon_3", "weapon_4", "weapon_5", "weapon_6"};
inline constexpr const char *kPreviousWeaponAction = "previous_weapon";

psx::input::KeyLayout keyLayout();
psx::input::TouchLayout touchLayout();

} // namespace c12
