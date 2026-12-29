// controls.h — C-12's controls: keyboard and mouse, controller, and touch screen. docs/controls.md gives the reasons.
#pragma once

#include "escape_key.h"
#include "key_layout.h"
#include "touch_layout.h"

#include <array>
#include <cstdint>

class Core;

namespace c12 {

// The actions no button of the pad has (WeaponChoice).
inline constexpr std::array<const char *, 6> kWeaponActions{
    "weapon_1", "weapon_2", "weapon_3", "weapon_4", "weapon_5", "weapon_6"};
inline constexpr const char *kPreviousWeaponAction = "previous_weapon";

// The visor while the third-person shooter mode has its button for aiming (VisorKey); nothing with the mode off.
inline constexpr const char *kVisorAction = "visor";

inline constexpr const char *kNextWeaponAction = "next_weapon";
inline constexpr const char *kLockOnAction = "lock_on";

psx::input::KeyLayout keyLayout();
psx::input::TouchLayout touchLayout();
// Next Weapon stands only while there is another weapon to take.
std::uint32_t touchButtonsShown(Core &core);
// What Esc does now (psx::game::GameRuntime::escapeStep), and whether Start ends what is on screen (skippable).
psx::input::EscapeStep escapeStep(Core &core);
bool skippable(Core &core);

} // namespace c12
