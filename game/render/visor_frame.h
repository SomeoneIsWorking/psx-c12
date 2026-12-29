// visor_frame.h — the frame of the visor (Visor_Draw, 0x80090214) and of a mounted gun (MountedGun_DrawFrame,
// 0x8008FAD4) at the drawn picture's edges, or no visor at all (the clear visor, plan 0033).
//
// The frame's lines start at the 512-wide buffer's edges; under a widening each row's left line moves to the drawn
// picture's left edge and its right line to the right edge, through the host packets of the table they are linked in.
// A mounted gun's lines from the middle stay there.
// The tint and the subtractive tile continue into the margins by themselves (psxport reads the other buffer's canvas).
// Evidence in c12-decomp docs/re-frontier.md (present.visor).

#pragma once

#include <cstdint>
#include <optional>

class Core;
class Game;

namespace c12 {

class VisorFrame {
public:
  static void registerOverrides(Game &game);

  // Moves the frame lines the last frame has into the table walked from `root`; nothing for another table, when
  // they did not fit or when no margin is drawn.
  void anchor(Core &core, std::uint32_t root) const;

private:
  // The walk root of the table the lines are linked in, and their packets.
  struct Lines {
    std::uint32_t root = 0;
    std::uint32_t first = 0;
    std::uint32_t count = 0;
  };

  // A frame's screen effect: the lines of an earlier frame's visor are no longer in any table.
  static void effectOverride(Core *core);
  static void visorOverride(Core *core);
  static void gunOverride(Core *core);
  static void draw(Core &core, std::uint32_t function, std::uint32_t lines);

  std::optional<Lines> lines_;
};

} // namespace c12
