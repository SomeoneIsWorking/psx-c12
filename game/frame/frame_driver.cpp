#include "frame/frame_driver.h"

#include "frame/vsync_continuation.h"
#include "frontend/publisher_card_skip.h"
#include "runtime/session.h"
#include "title/game_options.h"

#include "core.h"
#include "game.h"
#include "guest_executor.h"
#include "logic_frame.h"

#include <lucent/log.h>

#include <cstdlib>

namespace c12 {

FrameDriver::FrameDriver(Game &game) : game_(game) {
}

void FrameDriver::stepFrame(Core &core, std::uint32_t frame) {
  game_.perf.frameBegin();
  psx::frame::LogicFrame::begin(game_, frame);
  longTableContinuity(core).frameStart(core);
  warp_.apply(core);
  PublisherCardSkip::apply(core);
  stageAutosave(core).frameStart(core);
  optionsMenu(core).frameStart(core);
  followGameOptions(core);
  hangingCable(core).frameStart(core);

  game_.perf.markPre();

  auto &executor = core.executor();
  game_.perf.phaseBegin(GpuPerf::Phase::GameLogic);
  const auto result = executor.executeUntilExit(core.pc, psx::cpu::ExecutionBudget::untilFieldEdge(core));
  // The replaced VSync(n) (gameplay loop FUN_80038094 asks for 2) or a turn that ran out without one.
  game_.perf.phaseEnd(GpuPerf::Phase::GameLogic);
  const std::uint32_t fields = game_.timing.takeStepFields();
  if (result.reason == psx::cpu::ExecutionExitReason::FrameBoundary) {
    ++boundaries_;
    if (!resumeVsyncContinuation(core, result.guestPc)) {
      std::abort();
    }
  } else if (result.reason == psx::cpu::ExecutionExitReason::BudgetExhausted) {
    lucent::debug("c12.fields", "turn {} ran to the field edge without a wait at PC 0x{:08x}", frame, result.guestPc);
  } else {
    lucent::error("c12.fields",
                  "guest turn ended with {} at PC 0x{:08x} after {} cycles — ending the run at field {}",
                  psx::cpu::executionExitName(result.reason),
                  result.guestPc,
                  result.cycles,
                  frame);
    game_.run.requestEnd();
  }

  game_.perf.phaseBegin(GpuPerf::Phase::Present);
  game_.presentation.commit(&core, static_cast<int>(fields));
  game_.perf.phaseEnd(GpuPerf::Phase::Present);
  for (std::uint32_t field = 0; field < fields; ++field) {
    game_.spu_audio.frame();
  }
  fields_ += fields;
  longTableContinuity(core).frameEnd(core);
  game_.perf.frameEnd();
}

std::string FrameDriver::armWarp(std::uint32_t mission) {
  return warp_.arm(mission);
}

} // namespace c12
