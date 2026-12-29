#include "runtime/controls.h"

#include "core.h"
#include "facts/title_facts.h"
#include "host_input.h"
#include "title/enhancements.h"

#include <SDL3/SDL_scancode.h>

#include <algorithm>
#include <array>
#include <bit>
#include <string_view>

namespace c12 {
namespace {

using namespace psx::input;

// The visor stays up while its button is held, so holding Aim is the game's own first-person aim; in the
// third-person shooter mode Aim is its closer camera, and the visor has T and the right stick's click (VisorKey).
// A prompt shows the first action of its button that has a key or a controller button. The game's prompts stand in
// menus and story text, so Confirm and Back come before the actions of play. Those pages do not answer Start, so Enter
// is Confirm and P pauses.
constexpr std::array kLayout{
    KeyBinding{
        "confirm", "Confirm", kButtonCross, {SDL_SCANCODE_SPACE, SDL_SCANCODE_RETURN, SDL_SCANCODE_KP_ENTER}, {}},
    KeyBinding{"back", "Back", kButtonTriangle, {SDL_SCANCODE_BACKSPACE}, {}},
    KeyBinding{"use", "Use, Push, Pull", kButtonCross, {SDL_SCANCODE_E}, {kPadSouth}},
    KeyBinding{"fire", "Fire", kButtonCross, {kMouseLeft, SDL_SCANCODE_J}, {kPadRightTrigger}},
    KeyBinding{"aim", "Aim", kButtonR2, {kMouseRight, SDL_SCANCODE_V}, {kPadLeftTrigger}},
    KeyBinding{kVisorAction, "Visor (Third-Person Shooter)", 0, {SDL_SCANCODE_T}, {}},
    KeyBinding{"second_attack", "Second Attack", kButtonSquare, {SDL_SCANCODE_Q, kMouseMiddle}, {kPadWest}},
    KeyBinding{kLockOnAction, "Lock On, Strafe", kButtonR1, {SDL_SCANCODE_LSHIFT}, {kPadRightShoulder}},
    KeyBinding{"crouch", "Crouch", kButtonCircle, {SDL_SCANCODE_C, SDL_SCANCODE_LCTRL}, {kPadEast}},
    KeyBinding{"shield", "Shield", kButtonTriangle, {SDL_SCANCODE_F}, {kPadNorth}},
    KeyBinding{kNextWeaponAction, "Next Weapon", kButtonL1, {kWheelDown, SDL_SCANCODE_R}, {kPadLeftShoulder}},
    KeyBinding{kPreviousWeaponAction, "Previous Weapon", 0, {kWheelUp}, {}},
    KeyBinding{kWeaponActions[0], "Weapon 1", 0, {SDL_SCANCODE_1}, {}},
    KeyBinding{kWeaponActions[1], "Weapon 2", 0, {SDL_SCANCODE_2}, {}},
    KeyBinding{kWeaponActions[2], "Weapon 3", 0, {SDL_SCANCODE_3}, {}},
    KeyBinding{kWeaponActions[3], "Weapon 4", 0, {SDL_SCANCODE_4}, {}},
    KeyBinding{kWeaponActions[4], "Weapon 5", 0, {SDL_SCANCODE_5}, {}},
    KeyBinding{kWeaponActions[5], "Weapon 6", 0, {SDL_SCANCODE_6}, {}},
    KeyBinding{"inventory", "Inventory", kButtonSelect, {SDL_SCANCODE_TAB, SDL_SCANCODE_I}, {kPadBack}},
    KeyBinding{"pause", "Pause", kButtonStart, {SDL_SCANCODE_P}, {kPadStart}},
};

// Around the right thumb: Fire under it, Aim above, the rest on an arc around them. Fire is the game's Cross, so it
// also uses, pushes and pulls. Aim stays on after a tap, so the thumb is free to turn the view and fire; aiming finds
// the target, so Lock On stands here only once the player adds it.
constexpr std::array kTouch{
    TouchButton{"fire", "fire", kButtonCross, TouchCorner::BottomRight, 1.1F, 1.5F, 1.5F, true, false},
    TouchButton{"aim", "target", kButtonR2, TouchCorner::BottomRight, 0.75F, 3.05F, 1.15F, true, true},
    TouchButton{"second_attack", "sword", kButtonSquare, TouchCorner::BottomRight, 2.15F, 2.75F},
    TouchButton{"shield", "shield", kButtonTriangle, TouchCorner::BottomRight, 2.7F, 1.65F},
    TouchButton{"crouch", "crouch", kButtonCircle, TouchCorner::BottomRight, 2.5F, 0.55F},
    TouchButton{kNextWeaponAction, "swap", kButtonL1, TouchCorner::BottomRight, 3.6F, 0.55F},
    TouchButton{kLockOnAction, "lock_on", kButtonR1, TouchCorner::BottomRight, 3.8F, 1.65F, 1.0F, false, true, true},
    TouchButton{"pause", "pause", kButtonStart, TouchCorner::TopRight, 0.4F, 0.4F, 0.8F},
    TouchButton{"inventory", "bag", kButtonSelect, TouchCorner::TopRight, 1.6F, 0.4F, 0.8F},
};

} // namespace

psx::input::KeyLayout keyLayout() {
  return kLayout;
}

psx::input::TouchLayout touchLayout() {
  return {.buttons = kTouch, .look = true};
}

std::uint32_t touchButtonsShown(Core &core) {
  std::uint32_t shown = ~0U;
  const auto hide = [&shown](std::string_view id) {
    shown &= ~(1U << static_cast<unsigned>(std::ranges::find(kTouch, id, &TouchButton::id) - kTouch.begin()));
  };
  if (std::popcount(core.mem_r32(kWeaponsHeldAddress)) < 2) {
    hide(kNextWeaponAction);
  }
  if (shooterModeOn()) {
    hide(kLockOnAction); // the crosshair chooses the target there
  }
  return shown;
}

EscapeStep escapeStep(Core &core) {
  if (core.mem_r32(kSceneStateAddress) != kSceneStateRunning) {
    return {};
  }
  if (core.mem_r32(kGameModeAddress) != kGameModePaused) {
    return EscapeStep::pause(kButtonStart);
  }
  return EscapeStep::back(core.mem_r32(kPausePageAddress) == kPausePageMenu ? kButtonStart : kButtonTriangle);
}

bool skippable(Core &core) {
  const std::uint32_t scene = core.mem_r32(kSceneStateAddress);
  if (scene == kSceneStateFrontEnd) {
    const std::uint32_t module = core.mem_r32(kModuleSlotAddress);
    return module != 0u && core.mem_r32(module + kFrontEndState) == kFrontEndStateCard;
  }
  return scene == kSceneStateRunning && core.mem_r32(kActiveCinemaAddress) != 0u;
}

} // namespace c12
