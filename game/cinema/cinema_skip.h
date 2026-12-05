// cinema_skip.h — Start skips an in-game cinema (the mission briefings and scripted dialogue) as X does.
#pragma once

#include <cstdint>
#include <optional>

class Core;
class Game;

namespace c12 {

// Cinema_Update (0x80045918) tests the control table's skip action (X) and, from the cinema's 30th frame, takes its
// own skip. After each Pad_Scan that finds Start down while a cinema runs, the skip action is bound to Start's button
// until Start is up or the cinema is gone, so the guest's own test, consumption mark and skip run on Start. Start does
// nothing else in a cinema (its pause test, 0x800386BC, returns while 0x100 is set in the mission flags). Evidence in
// c12-decomp docs/re-frontier.md (frontend.cinema-skip).
class CinemaSkip {
public:
  static void registerOverrides(Game &game);

private:
  static void scanOverride(Core *core);
  void afterScan(Core &core);

  // The skip action's own button record while Start stands in for it.
  std::optional<std::uint32_t> boundSkip_;
};

} // namespace c12
