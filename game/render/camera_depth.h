// camera_depth.h — the main camera's depth range and depth cue, grown with the draw distance.
//
// A camera sorts everything it draws into its ordering table at z >> shift and culls models, effects and sprites
// past the end of that range; Camera_SetDepthRange(camera, n) sets the range to 1 << (15 - n) and the shift so the
// table spans it. Models and effects fade by the GTE depth cue SetFogNearFar loads when a camera is bound. The main
// camera's range is set again with n lowered until it covers the stretched far, and its depth cue is stretched by the
// same factor as the terrain's fade tables. Evidence in c12-decomp docs/re-frontier.md (world.distance).

#pragma once

#include "draw_distance.h"

#include <cstdint>
#include <optional>
#include <vector>

class Core;
class Game;

namespace c12 {

// The n each camera last asked Camera_SetDepthRange for; the grown ranges this owner sets are not recorded.
class CameraDepthRanges {
public:
  void record(std::uint32_t camera, std::uint32_t n);
  void setGrowing(bool growing) {
    growing_ = growing;
  }
  std::optional<std::uint32_t> retail(std::uint32_t camera) const;

private:
  struct Entry {
    std::uint32_t camera;
    std::uint32_t n;
  };
  std::vector<Entry> entries_;
  bool growing_ = false;
};

// The depth range argument that covers the retail range `n` grown by `distance`; 0 (a 0x8000 range) at most.
std::uint32_t grownDepthRange(std::uint32_t n, const psx::game::DrawDistance &distance);

// The GTE depth cue (DQA, DQB) stretched so the fade at z is retail's at z / scale. When DQA would leave its 16 bits
// it saturates and DQB keeps full fog at the stretched far.
struct DepthCue {
  std::int32_t dqa;
  std::int32_t dqb;
};
DepthCue stretchedDepthCue(DepthCue retail, const psx::game::DrawDistance &distance);

// Wraps Camera_SetDepthRange (records the retail range), both camera binders (grow the main camera's range) and
// SetFogNearFar (stretch the main camera's depth cue); at 0 percent the retail range and depth cue stand.
void installCameraDepthOverrides(Game &game);

void cameraSetDepthRange(Core *core);
void cameraDrawLists(Core *core);
void cameraApply(Core *core);
void setFogNearFar(Core *core);

} // namespace c12
