#include "frame/frame_driver.h"

#include "frame/vsync_continuation.h"
#include "frontend/publisher_card_skip.h"
#include "runtime/session.h"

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
  psx::frame::LogicFrame::begin(game_, frame);
  warp_.apply(core);
  PublisherCardSkip::apply(core);
  stageAutosave(core).frameStart(core);

  auto &executor = core.executor();
  const auto result = executor.executeUntilExit(core.pc, psx::cpu::ExecutionBudget::untilFieldEdge(core));
  // The replaced VSync(n) (gameplay loop FUN_80038094 asks for 2) or a turn that ran out without one.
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

  game_.presentation.commit(&core, static_cast<int>(fields));
  for (std::uint32_t field = 0; field < fields; ++field) {
    game_.spu_audio.frame();
  }
  fields_ += fields;
}

std::string FrameDriver::armWarp(std::uint32_t mission) {
  return warp_.arm(mission);
}

} // namespace c12
