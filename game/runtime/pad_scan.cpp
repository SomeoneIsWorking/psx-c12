#include "runtime/pad_scan.h"

#include "core.h"
#include "facts/title_facts.h"
#include "game.h"
#include "native_dispatch.h"
#include "runtime/session.h"
#include "shooter/guest_trace.h"

namespace c12 {
namespace {

void scanOverride(Core *host) {
  Core &core = *host;
  psx::cpu::callOriginalToReturn(core, kPadScanAddress, psx::cpu::ExecutionBudget::currentTurn(core), "C-12 pad scan");
  cinemaSkip(core).afterScan(core);
  const GuestCalls calls(core);
  shooterMode(core).afterScan(core);
}

} // namespace

void installPadScan(Game &game) {
  psx::cpu::installNativeOverride(game.core, kPadScanAddress, "c12::PadScan", scanOverride);
}

} // namespace c12
