// session.h — C-12's per-Core state, created with each Game.

#pragma once

#include "cinema/cinema_skip.h"
#include "game_runtime.h"
#include "render/camera_depth.h"
#include "render/cell_output.h"
#include "render/visor_frame.h"
#include "replay/draw_replay.h"
#include "save/stage_autosave.h"

class Core;

namespace c12 {

class Session final : public psx::game::TitleSessionState {
public:
  WorldVisibility visibility;
  DrawReplay drawReplay;
  VisorFrame visorFrame;
  CinemaSkip cinemaSkip;
  StageAutosave stageAutosave;
  CameraDepthRanges cameraDepthRanges;
};

// The per-Core title state of the Game `core` belongs to.
WorldVisibility &worldVisibility(Core &core);
DrawReplay &drawReplay(Core &core);
VisorFrame &visorFrame(Core &core);
CinemaSkip &cinemaSkip(Core &core);
StageAutosave &stageAutosave(Core &core);
CameraDepthRanges &cameraDepthRanges(Core &core);

} // namespace c12
