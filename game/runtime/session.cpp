#include "runtime/session.h"

#include "core.h"
#include "game.h"

namespace c12 {

WorldVisibility &worldVisibility(Core &core) {
  return static_cast<Session &>(*core.game->sessionState).visibility;
}

DrawReplay &drawReplay(Core &core) {
  return static_cast<Session &>(*core.game->sessionState).drawReplay;
}

VisorFrame &visorFrame(Core &core) {
  return static_cast<Session &>(*core.game->sessionState).visorFrame;
}

CinemaSkip &cinemaSkip(Core &core) {
  return static_cast<Session &>(*core.game->sessionState).cinemaSkip;
}

StageAutosave &stageAutosave(Core &core) {
  return static_cast<Session &>(*core.game->sessionState).stageAutosave;
}

VisorAim &visorAim(Core &core) {
  return static_cast<Session &>(*core.game->sessionState).visorAim;
}

ShooterMode &shooterMode(Core &core) {
  return static_cast<Session &>(*core.game->sessionState).shooterMode;
}

WeaponChoice &weaponChoice(Core &core) {
  return static_cast<Session &>(*core.game->sessionState).weaponChoice;
}

PromptIcons &promptIcons(Core &core) {
  return static_cast<Session &>(*core.game->sessionState).promptIcons;
}

psx::input::MouseTurn &mouseTurn(Core &core) {
  return static_cast<Session &>(*core.game->sessionState).mouseTurn;
}

OptionsMenu &optionsMenu(Core &core) {
  return static_cast<Session &>(*core.game->sessionState).optionsMenu;
}

HangingCable &hangingCable(Core &core) {
  return static_cast<Session &>(*core.game->sessionState).hangingCable;
}

LongTableContinuity &longTableContinuity(Core &core) {
  return static_cast<Session &>(*core.game->sessionState).longTable;
}

SaveList &saveList(Core &core) {
  return static_cast<Session &>(*core.game->sessionState).saveList;
}

FarPackets &farPackets(Core &core) {
  return static_cast<Session &>(*core.game->sessionState).farPackets;
}

} // namespace c12
