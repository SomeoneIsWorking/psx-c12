#include "shooter/visor_key.h"

#include "core.h"
#include "facts/title_facts.h"
#include "game.h"
#include "runtime/controls.h"

namespace c12 {
namespace {

constexpr std::uint16_t kButtonPressed = 0x1u;
constexpr std::uint16_t kButtonReleased = 0x4u;
constexpr std::uint16_t kButtonState = kButtonPressed | kButtonDown | kButtonReleased;
constexpr std::uint32_t kRightStickClick = kRecentreButton;
// A visor the guest does not raise in this many ticks (he climbs, or falls) is given up.
constexpr int kPatience = 8;

} // namespace

bool VisorKey::pressed(Core &core) {
  const bool down =
      core.game->pad.actionDown(kVisorAction) || (core.mem_r16(kHeldButtonsAddress) & kRightStickClick) != 0u;
  const bool edge = down && !keyDown_;
  keyDown_ = down;
  return edge;
}

bool VisorKey::takeAim(Core &core) {
  const std::uint32_t button = core.mem_r32(core.mem_r32(kControlTableAddress) + kControlVisorAction);
  const std::uint16_t flags = core.mem_r16(button + kButtonFlags);
  const bool aim = (flags & kButtonDown) != 0u;
  const bool worn = core.mem_r16(kVisorModeAddress) == kVisorModeWorn;
  if (pressed(core)) {
    up_ = !up_;
    worn_ = false;
    waited_ = 0;
  } else if (up_ && (worn ? (flags & kButtonPressed) != 0u : (worn_ || ++waited_ > kPatience))) {
    // The aim button goes back to the shoulder, and what took the visor off (a scene) leaves it off.
    up_ = false;
  }
  worn_ = up_ && (worn_ || worn);
  std::uint16_t state = 0;
  if (up_) {
    state = sent_ ? kButtonDown : kButtonDown | kButtonPressed;
  } else if (sent_) {
    state = kButtonReleased;
  } else {
    core.mem_w32(button + kButtonTaken, 0u);
  }
  sent_ = up_;
  core.mem_w16(button + kButtonFlags, static_cast<std::uint16_t>((flags & ~kButtonState) | state));
  return aim && !worn;
}

void VisorKey::rest() {
  *this = {};
}

} // namespace c12
