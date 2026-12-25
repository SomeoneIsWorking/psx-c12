// camera_depth.h — the main camera's depth reach and depth cue, grown with the draw distance.
//
// A camera sorts what it draws into its ordering table at z >> shift; models cull past the table and effects past its
// depth range (+0x72). With the distance increased the main camera draws into a longer table at its own shift, held in
// the title data window: from its first bind after each submit its build table is that table, its length covers the
// stretched range and its range is the stretched far, so near draws sort, bias and reject in the slots retail uses.
// Gfx_SwapAndSubmit gets the long table's packets spliced, farthest first, into the camera's own table and its retail
// fields back, so DrawOTag walks main RAM only. Models and effects fade by the GTE depth cue SetFogNearFar loads, which
// is stretched by the same factor as the terrain's fade tables. Evidence in c12-decomp docs/re-frontier.md
// (world.distance).

#pragma once

#include "draw_distance.h"

#include <cstdint>
#include <functional>

class Core;
class Game;

namespace c12 {

// Whether the main camera draws into the long table now.
bool longTableActive(Core &core);

// The GTE depth cue (DQA, DQB) stretched so the fade at z is retail's at z / scale. When DQA would leave its 16 bits
// it saturates and DQB keeps full fog at the stretched far.
struct DepthCue {
  std::int32_t dqa;
  std::int32_t dqb;
};
DepthCue stretchedDepthCue(DepthCue retail, const psx::game::DrawDistance &distance);

// Maps the title data window and wraps both camera binders (lengthen the main camera's table), Gfx_SwapAndSubmit
// (splice it back), Camera_ClearTables (retail fields before the clear), Effect_Draw (a range-sized effect keeps the
// retail range) and SetFogNearFar (stretch the main camera's depth cue); at 0 percent the retail table and depth cue
// stand.
void installCameraDepthOverrides(Game &game);

// Where DrawOTag will walk the table at `table` of `length` entries from: its last entry, or for the long table the
// last entry of the main camera's own build table it is spliced into.
std::uint32_t orderingTableRoot(Core &core, std::uint32_t table, std::uint32_t length);

// When the main camera's build table is the long table, splices it into the camera's own build table through `write`
// and returns that table's walk root; 0 otherwise.
std::uint32_t spliceLongTable(Core &core, const std::function<void(std::uint32_t, std::uint32_t)> &write);

// A machine state from before the title data window was saved leaves the main camera on a long table it does not carry.
// The window holds where the guest was at the last frame's end; when the guest is elsewhere the table is built again,
// empty: that frame's own packets are lost and the next draws whole.
class LongTableContinuity {
public:
  void frameStart(Core &core);
  void frameEnd(Core &core);

private:
  struct Mark {
    std::uint32_t frame = 0;
    std::uint32_t packetCursor = 0;

    friend bool operator==(const Mark &, const Mark &) = default;
  };
  static Mark read(Core &core);
};

// While it lives the main camera's range field is the retail one, for game logic that reads it as a signed half word.
class RetailDepthRange {
public:
  explicit RetailDepthRange(Core &core);
  ~RetailDepthRange();
  RetailDepthRange(const RetailDepthRange &) = delete;
  RetailDepthRange &operator=(const RetailDepthRange &) = delete;

private:
  Core &core_;
  std::uint32_t camera_ = 0; // 0 when the range was the retail one already
  std::uint16_t stretched_ = 0;
};

} // namespace c12
