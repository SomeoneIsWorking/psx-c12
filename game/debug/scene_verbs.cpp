#include "debug/scene_verbs.h"

#include "core.h"
#include "debug/mission_warp.h"
#include "facts/title_facts.h"
#include "guest_call.h"
#include "runtime/session.h"
#include "shooter/guest_trace.h"

#include <lucent/log.h>

#include <cstdint>
#include <string_view>
#include <utility>

namespace c12 {
namespace {

constexpr const char *kOwner = "c12::SceneVerbs";
constexpr std::uint32_t kPlaceUnits = 4096;

bool pageUp(Core &core) {
  return core.mem_r32(kSceneStateAddress) != kSceneStateFrontEnd && core.mem_r32(kLoadPageShownAddress) != 0u;
}

std::string_view screen(Core &core) {
  const std::uint32_t scene = core.mem_r32(kSceneStateAddress);
  if (scene == kSceneStateFrontEnd) {
    return MissionWarp::legal(core) ? "menu" : "front";
  }
  if (pageUp(core)) {
    return "page";
  }
  if (scene != kSceneStateRunning || core.mem_r32(kLeaveRequestAddress) != 0u) {
    return "loading";
  }
  if (core.mem_r32(kActiveCinemaAddress) != 0u) {
    return "cinema";
  }
  return core.mem_r32(kGameModeAddress) != 0u ? "paused" : "play";
}

template <typename Wanted> std::uint32_t findObject(Core &core, Wanted wanted) {
  for (std::uint32_t object = core.mem_r32(kObjectListHead); object != 0u && object != kObjectListSentinel;
       object = core.mem_r32(object + kObjectNext)) {
    if (wanted(core.mem_r32(object + kObjectRecord))) {
      return object;
    }
  }
  return 0u;
}

} // namespace

std::string SceneVerbs::skip(Core &core) {
  if (pageUp(core)) {
    std::uint32_t text = core.mem_r32(kLoadPageTextAddress);
    while (core.mem_r8(text) != 0u) {
      ++text;
    }
    core.mem_w32(kLoadPageTextAddress, text);
    core.mem_w16(kLoadPageFlagsAddress,
                 static_cast<std::uint16_t>(core.mem_r16(kLoadPageFlagsAddress) & ~kLoadPageWaits));
    return "ok: the page ends";
  }
  const std::uint32_t cinema = core.mem_r32(kActiveCinemaAddress);
  if (cinema == 0u) {
    return "nothing to skip";
  }
  const std::uint32_t flags = core.mem_r32(cinema + kCinemaFlags);
  if ((flags & kCinemaSkipped) != 0u) {
    return "ok: the cinema is ending";
  }
  if (!MissionWarp::inPlay(core) || (flags & kCinemaNoSkip) != 0u ||
      core.mem_r32(cinema + kCinemaTicks) < kCinemaSkipFrom) {
    return "the cinema cannot be skipped yet";
  }
  if (core.mem_r32(cinema + kCinemaKeepsStream) == 0u && (core.mem_r32(kStreamFlagsAddress) & kStreamSpeaks) != 0u) {
    psx::cpu::callGuestNow(core, kOwner, kStreamEndAddress, 1u);
  }
  core.mem_w32(cinema + kCinemaFlags, core.mem_r32(cinema + kCinemaFlags) | kCinemaSkipped);
  return "ok: the cinema ends";
}

std::string SceneVerbs::state(Core &core) {
  std::string reply = lucent::format("{} mission {}", screen(core), core.mem_r32(kMissionIndexAddress));
  const std::uint32_t player = core.mem_r32(kPlayerPointerAddress);
  if (core.mem_r32(kSceneStateAddress) != kSceneStateRunning || player == 0u) {
    return reply;
  }
  const std::uint32_t place = player + kObjectTransform + kMatrixTranslation;
  const std::uint32_t flags = core.mem_r32(core.mem_r32(player + kObjectActor) + kActorFlags);
  const ShooterMode &mode = shooterMode(core);
  reply += lucent::format(" at {} {} {} yaw {} weapon {} visor {}",
                          static_cast<std::int32_t>(core.mem_r32(place)),
                          static_cast<std::int32_t>(core.mem_r32(place + 4u)),
                          static_cast<std::int32_t>(core.mem_r32(place + 8u)),
                          core.mem_r16(core.mem_r32(player + kObjectBody) + kBodyYaw) & kAngleMask,
                          core.mem_r32(kCurrentWeaponAddress),
                          core.mem_r16(kVisorModeAddress));
  for (const auto &[flag, word] : {std::pair{kActorClimbing, " climbing"},
                                   std::pair{kActorPushing, " pushing"},
                                   std::pair{kActorCrouched, " crouched"}}) {
    if ((flags & flag) != 0u) {
      reply += word;
    }
  }
  if (mode.pivot()) {
    reply += lucent::format(" shoulder, enemy {:08x}", mode.enemy());
  }
  return reply;
}

std::string SceneVerbs::place(Core &core, const psx::game::DebugValues &values) {
  if (!MissionWarp::inPlay(core)) {
    return "Vaughan is placed only in play";
  }
  const std::uint32_t player = core.mem_r32(kPlayerPointerAddress);
  const std::uint32_t body = core.mem_r32(player + kObjectBody);
  for (std::uint32_t axis = 0; axis < 3u; ++axis) {
    const std::uint32_t at = values.u32(axis);
    core.mem_w32(player + kObjectTransform + kMatrixTranslation + 4u * axis, at);
    core.mem_w32(body + kBodyExact + 4u * axis, at * kPlaceUnits);
    core.mem_w16(body + kBodyPosition + 2u * axis, static_cast<std::uint16_t>(at));
  }
  if (values.has(3)) {
    core.mem_w16(body + kBodyYaw, static_cast<std::uint16_t>(values.u32(3)));
    core.mem_w32(body, core.mem_r32(body) | kBodyTurned);
  }
  return "ok: placed";
}

std::string SceneVerbs::gun(Core &core) {
  if (!MissionWarp::inPlay(core)) {
    return "a gun is taken only in play";
  }
  // As the seat's own code takes it when its state names no gun: the section's first.
  const std::uint32_t seat = findObject(core, [&core](std::uint32_t record) {
    return core.mem_r16(record + kRecordKind) == kKindGunSeat;
  });
  if (seat == 0u) {
    return "no mounted gun is in this section";
  }
  const std::uint32_t state = core.mem_r32(seat + kObjectState);
  const std::uint32_t gun = findObject(core, [&core](std::uint32_t record) {
    return core.mem_r16(record + kRecordKind) == kKindMountedGun;
  });
  if (gun == 0u) {
    return "the seat's gun is not there";
  }
  core.mem_w32(state + kGunSeatFlags, kGunSeatHis);
  const std::uint32_t place = core.mem_r32(kPlayerPointerAddress) + kObjectTransform + kMatrixTranslation;
  for (std::uint32_t word = 0; word < 12u; word += 4u) {
    core.mem_w32(state + kGunSeatTakenAt + word, core.mem_r32(place + word));
  }
  psx::cpu::callGuestNow(core, kOwner, kVisorSetModeAddress, kVisorModeGun, gun);
  return "ok: takes the gun; what it sees is drawn only while Vaughan stands at it";
}

std::string SceneVerbs::look(Core &core, const psx::game::DebugValues &values) {
  return shooterMode(core).lookAt({static_cast<double>(values.value(0)),
                                   static_cast<double>(values.value(1)),
                                   static_cast<double>(values.value(2))})
             ? "ok: looks there"
             : "the shooter mode does not have the view";
}

} // namespace c12
