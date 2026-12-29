// session.h — C-12's per-Core state, created with each Game.

#pragma once

#include "camera/visor_aim.h"
#include "cinema/cinema_skip.h"
#include "frontend/options_menu.h"
#include "game_runtime.h"
#include "input/mouse_look.h"
#include "render/camera_depth.h"
#include "render/cell_output.h"
#include "render/far_packets.h"
#include "render/hanging_cable.h"
#include "render/prompt_icons.h"
#include "render/visor_frame.h"
#include "replay/draw_replay.h"
#include "runtime/weapon_choice.h"
#include "save/save_list.h"
#include "save/stage_autosave.h"
#include "shooter/shooter_mode.h"

class Core;

namespace c12 {

class Session final : public psx::game::TitleSessionState {
public:
  WorldVisibility visibility;
  DrawReplay drawReplay;
  VisorFrame visorFrame;
  VisorAim visorAim;
  ShooterMode shooterMode;
  WeaponChoice weaponChoice;
  PromptIcons promptIcons;
  psx::input::MouseTurn mouseTurn;
  CinemaSkip cinemaSkip;
  StageAutosave stageAutosave;
  SaveList saveList;
  OptionsMenu optionsMenu;
  HangingCable hangingCable;
  LongTableContinuity longTable;
  FarPackets farPackets;
};

// The per-Core title state of the Game `core` belongs to.
WorldVisibility &worldVisibility(Core &core);
DrawReplay &drawReplay(Core &core);
VisorFrame &visorFrame(Core &core);
VisorAim &visorAim(Core &core);
ShooterMode &shooterMode(Core &core);
WeaponChoice &weaponChoice(Core &core);
PromptIcons &promptIcons(Core &core);
psx::input::MouseTurn &mouseTurn(Core &core);
CinemaSkip &cinemaSkip(Core &core);
StageAutosave &stageAutosave(Core &core);
SaveList &saveList(Core &core);
OptionsMenu &optionsMenu(Core &core);
HangingCable &hangingCable(Core &core);
LongTableContinuity &longTableContinuity(Core &core);
FarPackets &farPackets(Core &core);

} // namespace c12
