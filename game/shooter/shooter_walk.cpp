#include "shooter/shooter_walk.h"

#include "camera/view_matrix.h"
#include "core.h"
#include "facts/title_facts.h"
#include "native_dispatch.h"

#include <algorithm>
#include <cmath>

namespace c12 {
namespace {

constexpr std::uint32_t kPlayerArgument = 4;
constexpr std::uint32_t kStrafeArgument = 5;
constexpr double kFullPush = 124.0;
// Body speeds: retail's strafe, its jog and its full run.
constexpr double kWalk = 3072.0;
constexpr double kJog = 5800.0;
constexpr double kRun = 10500.0;
constexpr double kQuicken = 1900.0; // the most the pace changes in a tick
constexpr double kSlow = 2800.0;
constexpr double kRunPush = 0.75;
constexpr double kRunWithin = 0x2C0; // of straight ahead
constexpr double kLegsTurn = 0x400;  // Player_Strafe turns the legs this far at once
// Player_Strafe's own split of moving ahead and backing away.
constexpr double kAheadFrom = -0x58D;
constexpr double kAheadTo = 0x273;

// Player_Strafe stands him still while his legs turn further than it does at once: starts the turn that much nearer.
void readyLegs(Core &core, std::uint32_t body, double moveYaw, double viewYaw) {
  const double aside = turnBetween(moveYaw, viewYaw);
  const double legs = aside >= kAheadFrom && aside < kAheadTo ? moveYaw : moveYaw + kUnitsPerTurn / 2.0;
  const double turn = turnBetween(core.mem_r32(kPlayerYawAddress), legs);
  if (std::abs(turn) <= kLegsTurn) {
    return;
  }
  const auto start = static_cast<std::uint32_t>(std::lround(legs - std::copysign(kLegsTurn - 1.0, turn))) & kAngleMask;
  core.mem_w32(kPlayerYawAddress, start);
  core.mem_w16(body + kBodyYaw, static_cast<std::uint16_t>(start));
}

} // namespace

void ShooterWalk::rest() {
  pace_ = 0.0;
}

void ShooterWalk::move(Core &core, std::uint32_t player, double yaw, bool aiming) {
  const std::uint32_t actor = core.mem_r32(player + kObjectActor);
  const std::uint32_t body = core.mem_r32(player + kObjectBody);
  const std::uint32_t speed = core.mem_r32(actor + kActorMoveSpeed);
  const double push = std::min(speed / kFullPush, 1.0);
  const double moveYaw = core.mem_r32(actor + kActorMoveYaw);
  if (speed != 0u) {
    core.mem_w32(actor + kActorMoveSpeed, std::min(speed, kStickRuns - 1u));
    core.mem_w32(kPlayerMoveBitsAddress, core.mem_r32(kPlayerMoveBitsAddress) | kMoveByStick);
    readyLegs(core, body, moveYaw, yaw);
  }
  core.r[kPlayerArgument] = player;
  core.r[kStrafeArgument] = 1u;
  psx::cpu::callOriginalToReturn(
      core, kPlayerMoveAddress, psx::cpu::ExecutionBudget::currentTurn(core), "C-12 shooter movement");

  const std::uint32_t moves = core.mem_r32(body);
  const std::uint32_t flags = core.mem_r32(actor + kActorFlags);
  if ((moves & (kBodyMovesForward | kBodyMovesBack)) == 0u || (flags & kActorCrouched) != 0u) {
    pace_ = 0.0;
    return;
  }
  const bool runs = !aiming && push > kRunPush && (moves & kBodyMovesForward) != 0u &&
                    std::abs(turnBetween(yaw, moveYaw)) <= kRunWithin;
  const double wanted = runs ? kRun : (aiming ? kWalk : kJog) * std::max(push, 0.4);
  pace_ = std::clamp(wanted, std::max(pace_, kWalk / 2.0) - kSlow, std::max(pace_, kWalk / 2.0) + kQuicken);
  core.mem_w32(body + kBodySpeed, static_cast<std::uint32_t>(std::lround(pace_)));
  if (runs && pace_ > kJog) {
    core.mem_w32(body, moves | kBodyRuns);
    core.mem_w32(actor + kActorActions, (core.mem_r32(actor + kActorActions) & ~kActionWalk) | kActionRun);
    core.mem_w32(actor + kActorFlags, (flags & ~kActorWalking) | kActorRunning);
  }
}

} // namespace c12
