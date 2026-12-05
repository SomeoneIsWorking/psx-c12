#include "cinema/cinema_skip.h"

#include "core.h"
#include "facts/title_facts.h"
#include "game.h"
#include "native_dispatch.h"
#include "runtime/session.h"

#include <lucent/log.h>

namespace c12 {

void CinemaSkip::registerOverrides(Game &game) {
  psx::cpu::installNativeOverride(game.core, kPadScanAddress, "c12::CinemaSkip", scanOverride);
}

void CinemaSkip::scanOverride(Core *host) {
  Core &core = *host;
  psx::cpu::callOriginalToReturn(core, kPadScanAddress, psx::cpu::ExecutionBudget::currentTurn(core), "C-12 pad scan");
  cinemaSkip(core).afterScan(core);
}

void CinemaSkip::afterScan(Core &core) {
  const std::uint32_t controls = core.mem_r32(kControlTableAddress);
  const std::uint32_t slot = controls + kControlSkipAction;
  const std::uint32_t start = core.mem_r32(controls + kControlPauseAction);
  const bool bind =
      core.mem_r32(kActiveCinemaAddress) != 0u && (core.mem_r16(start + kButtonFlags) & kButtonDown) != 0u;
  if (!bind && boundSkip_) {
    core.mem_w32(slot, *boundSkip_);
    boundSkip_.reset();
  }
  if (!bind || boundSkip_) {
    return;
  }
  boundSkip_ = core.mem_r32(slot);
  core.mem_w32(slot, start);
  lucent::info("c12-skip", "Start stands in for the cinema skip");
}

} // namespace c12
