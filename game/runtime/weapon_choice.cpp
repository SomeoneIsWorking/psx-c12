#include "runtime/weapon_choice.h"

#include "core.h"
#include "facts/title_facts.h"
#include "game.h"
#include "guest_call.h"
#include "runtime/controls.h"

#include <lucent/log.h>

namespace c12 {
namespace {

constexpr const char *kOwner = "C-12 weapon choice";
constexpr std::uint32_t kPreviousBit = 1u << kWeapons;

} // namespace

void WeaponChoice::tick(Core &core) {
  std::uint32_t down = 0;
  for (std::uint32_t weapon = 0; weapon < kWeapons; ++weapon) {
    down |= core.game->pad.actionDown(kWeaponActions[weapon]) ? 1u << weapon : 0u;
  }
  down |= core.game->pad.actionDown(kPreviousWeaponAction) ? kPreviousBit : 0u;
  const std::uint32_t pressed = down & ~held_;
  held_ = down;
  const std::uint32_t current = core.mem_r32(kCurrentWeaponAddress);
  const std::uint32_t carried = core.mem_r32(kWeaponsHeldAddress);
  if (pressed == 0u || current >= kWeapons) {
    return;
  }
  std::uint32_t wanted = current;
  for (std::uint32_t weapon = 0; weapon < kWeapons; ++weapon) {
    if ((pressed & carried & (1u << weapon)) != 0u) {
      wanted = weapon;
    }
  }
  if ((pressed & kPreviousBit) != 0u) {
    do {
      wanted = (wanted + kWeapons - 1u) % kWeapons;
    } while (wanted != current && (carried & (1u << wanted)) == 0u);
  }
  if (wanted != current) {
    lucent::debug("weapon", "{} to {} of 0x{:02X}", current, wanted, carried);
    psx::cpu::callGuestNow(core, kOwner, kWeaponSelectAddress, wanted);
  }
}

} // namespace c12
