// static_screen.h — the GAME OVER static over the whole drawn picture.
//
// Static_Draw covers the 512-column buffer with SPRTs of one noise texture, a shuffled palette loaded before each, over
// a subtractive TILE the size of the buffer. Beside the buffer the same columns repeat, each copy drawn right after the
// sprite it repeats so it takes that sprite's palette, and the TILE reaches the drawn edges.
#pragma once

class Core;
class Game;

namespace c12 {

void installStaticScreen(Game &game);

} // namespace c12
