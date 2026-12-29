// pad_scan.h — what the port does with the buttons once a tick, right after the guest read them.
#pragma once

class Game;

namespace c12 {

// Wraps Pad_Scan: CinemaSkip and ShooterMode follow it.
void installPadScan(Game &game);

} // namespace c12
