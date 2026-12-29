#include "debug/mission_warp.h"

#include "core.h"
#include "facts/title_facts.h"
#include "guest_call.h"

#include <lucent/log.h>

namespace c12 {

bool MissionWarp::legal(Core &core) {
  if (core.mem_r32(kSceneStateAddress) != kSceneStateFrontEnd) {
    return inPlay(core);
  }
  const std::uint32_t module = core.mem_r32(kModuleSlotAddress);
  if (core.mem_r32(kLeaveRequestAddress) != 0u || module == 0u) {
    return false;
  }
  const std::uint32_t state = core.mem_r32(module + kFrontEndState);
  return state == kFrontEndStateTitle || state == kFrontEndStateMenu;
}

bool MissionWarp::inPlay(Core &core) {
  return core.mem_r32(kSceneStateAddress) == kSceneStateRunning && core.mem_r32(kGameModeAddress) == 0u &&
         core.mem_r32(kLeaveRequestAddress) == 0u && core.pc == kFrameLoopVSyncReturn;
}

std::string MissionWarp::name(Core &core, std::uint32_t mission) {
  const std::uint32_t text = core.mem_r32(kLevelTableAddress + mission * kLevelRecordStride + kLevelModuleName);
  std::string result;
  for (std::uint32_t i = 0; i < kLevelModuleNameMax; ++i) {
    const char c = static_cast<char>(core.mem_r8(text + i));
    if (c == '\0') {
      break;
    }
    result.push_back(c);
  }
  return result;
}

std::vector<std::uint32_t> MissionWarp::chain(Core &core) {
  std::vector<std::uint32_t> missions;
  std::uint32_t mission = kFirstMission;
  while (missions.size() <= kLastMission) {
    missions.push_back(mission);
    const std::uint32_t next = core.mem_r16(kLevelTableAddress + mission * kLevelRecordStride + kLevelNextMission);
    if (next == mission || next > kLastMission) {
      break;
    }
    mission = next;
  }
  return missions;
}

std::string MissionWarp::arm(std::uint32_t mission) {
  armed_ = mission;
  return lucent::format("ok: warp armed for mission {}", mission);
}

std::string MissionWarp::enterSection(Core &core, std::uint32_t section) {
  if (!inPlay(core)) {
    return "a section is entered only in play";
  }
  const std::uint32_t world = core.mem_r32(kWorldAddress);
  const std::uint32_t sections = 0u - core.mem_r32(core.mem_r32(world + kWorldSections) + kSectionsCount);
  const std::uint32_t table = core.mem_r32(core.mem_r32(world + kWorldPlaces) + kPlacesTable);
  const auto placesOf = [&](std::uint32_t of) {
    std::vector<std::uint32_t> places(core.mem_r16(table + 8u * of));
    for (std::uint32_t i = 0; i < places.size(); ++i) {
      places[i] = core.mem_r32(table + 8u * of + 4u) + i * kPlaceStride;
    }
    return places;
  };
  if (section >= sections) {
    return lucent::format("this mission has {} section(s)", sections);
  }
  for (std::uint32_t from = 0; from < sections; ++from) {
    for (const std::uint32_t exit : placesOf(from)) {
      if (from == section || (core.mem_r16(exit + kPlaceFlags) & kPlaceActs) == 0u ||
          (core.mem_r8(exit + kPlaceEffects) & kPlaceLeaves) != kPlaceLeaves) {
        continue;
      }
      for (const std::uint32_t place : placesOf(section)) {
        if (((core.mem_r16(place + kPlaceId) ^ core.mem_r16(exit + kPlaceTarget)) & kPlaceIdMask) == 0u) {
          core.mem_w32(core.mem_r32(core.mem_r32(kPlayerPointerAddress) + kObjectActor) + kActorExit, place);
          psx::cpu::callGuestNow(core, "c12::MissionWarp", kSectionLeaveAddress);
          return lucent::format("ok: to section {} of {}", section, sections);
        }
      }
    }
  }
  return lucent::format("no exit leads to section {} of {}", section, sections);
}

std::optional<std::uint32_t> MissionWarp::apply(Core &core) {
  if (!armed_ || !legal(core)) {
    return std::nullopt;
  }
  const std::uint32_t mission = *armed_;
  armed_.reset();
  core.mem_w32(kMissionIndexAddress, mission);
  core.mem_w32(kMissionSectionAddress, 0u);
  if (core.mem_r32(kSceneStateAddress) == kSceneStateFrontEnd) {
    core.mem_w32(kSceneStateAddress, kSceneStateLoads); // as NEW GAME leaves it
  }
  core.mem_w32(kLeaveRequestAddress, kLeaveNextMission);
  lucent::info("c12-warp", "mission {} requested", mission);
  return mission;
}

} // namespace c12
