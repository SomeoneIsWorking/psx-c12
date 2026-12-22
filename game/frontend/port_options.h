// port_options.h — the port's settings as rows of the front end's own OPTIONS menu.
//
// The menu is a list of {text, next state, enabled} the front end's step moves the cursor over and its draw prints, so
// a row is two of its unused items' worth of label and one item whose next state is the menu itself: Cross clicks and
// stays. Left and Right step the row under the cursor.
#pragma once

#include "frontend/text_slot.h"

#include <array>
#include <cstddef>
#include <cstdint>

class Core;

namespace c12 {

class PortOptions {
public:
  // At a frame start, before the guest turn.
  void frameStart(Core &core);

private:
  static constexpr std::size_t kRows = 2;

  void step(Core &core, std::uint32_t menu);
  bool show(Core &core, std::uint32_t menu);
  // The menu's draw as many rows higher as the port adds, so the last stays clear of the button prompts.
  void raise(Core &core, std::uint32_t module, bool up);
  static void drawRaised(Core *core);

  // Text table slots no front-end text fills.
  std::array<TextSlot, kRows> labels_{TextSlot(0x12Eu), TextSlot(0x12Fu)};
  // The menu took its input this frame: it was already up the frame before.
  bool wasUp_ = false;
  // Menu draw the raised one stands in for; 0 for none.
  std::uint32_t raised_ = 0;
};

} // namespace c12
