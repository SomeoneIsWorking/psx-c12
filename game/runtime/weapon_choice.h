// weapon_choice.h — a weapon picked by its number key, and the one before by the wheel.
//
// Weapon_Next is the only choice the disc offers: the weapon button, one step on. It runs from Hud_DrawWeapon, which
// the guest calls once a tick while the weapon is shown and can change; the same place takes the player's direct choice
// here and puts it in hand with the guest's own Weapon_Select, among the weapons he carries.
#pragma once

#include <array>
#include <cstdint>

class Core;

namespace c12 {

class WeaponChoice {
public:
  // From the override of Hud_DrawWeapon, before the guest's own body.
  void tick(Core &core);

private:
  std::uint32_t held_ = 0; // the choice keys down at the last tick, one bit each
};

} // namespace c12
