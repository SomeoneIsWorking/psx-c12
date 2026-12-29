#include "replay/draw_replay.h"

#include "core.h"
#include "facts/title_facts.h"
#include "game.h"
#include "native_dispatch.h"
#include "runtime/session.h"

namespace c12 {
namespace {

// Sound_SetPitch: the draw of a sounding object sets its playing voice's pitch. It is the
// only sound call that writes the sound chip at once; the others leave their work to the sound update.
constexpr std::uint32_t kSetPitch = 0x800610B4u;

// A replayed draw makes no sound.
void setPitchOverride(Core *core) {
  if (!drawReplay(*core).frame().replaying()) {
    psx::cpu::callOriginalToReturn(*core, kSetPitch, psx::cpu::ExecutionBudget::currentTurn(*core), "C-12 sound pitch");
  }
}

} // namespace

DrawReplay::DrawReplay() : frame_(section_, {}, sources_) {
}

void DrawReplay::sectionOverride(Core *core) {
  drawReplay(*core).frame().beforeDraw(*core);
  psx::cpu::callOriginalToReturn(
      *core, kDrawSectionAddress, psx::cpu::ExecutionBudget::currentTurn(*core), "C-12 draw section");
}

void DrawReplay::registerOverrides(Game &game) {
  psx::cpu::installNativeOverride(game.core, kDrawSectionAddress, "C-12 draw replay sample", sectionOverride);
  psx::cpu::installNativeOverride(game.core, kSetPitch, "C-12 sound pitch", setPitchOverride);
  CameraMotion::registerOverrides(game);
}

} // namespace c12
