#include "debug/debug_menu.h"

#include "core.h"
#include "debug/mission_warp.h"
#include "debug/scene_verbs.h"
#include "facts/title_facts.h"
#include "frame/frame_driver.h"
#include "game.h"
#include "guest_call.h"

#include <lucent/log.h>

#include <vector>

namespace c12 {

DebugMenu::DebugMenu() {
  warp({
      .levels = {"mission"},
      .places =
          [](Core &core) {
            std::vector<psx::game::WarpPlace> missions;
            for (std::uint32_t mission : MissionWarp::chain(core)) {
              missions.push_back({
                  .name = lucent::format("{:02} {}", mission, MissionWarp::name(core, mission)),
                  .arrive =
                      [mission](Core &c) {
                        return c.game->frameDriverAs<FrameDriver>().armWarp(mission);
                      },
              });
            }
            return missions;
          },
      .refusal =
          [](Core &core) {
            return core.game->frameDriverIf<FrameDriver>() != nullptr && MissionWarp::legal(core)
                       ? std::string()
                       : "a warp is legal only in the title menu or in play, with no pause view or leave request";
          },
  });
  verb({
      .name = "section",
      .summary = "enter another section of this mission, where one of its exits leads",
      .params = {psx::game::DebugParam::integer("section", 0, 7)},
      .run =
          [](const psx::game::DebugCall &call) {
            call.reply = MissionWarp::enterSection(call.core, static_cast<std::uint32_t>(call.values.value(0)));
          },
  });
  verb({
      .name = "die",
      .summary = "Vaughan dies as of a hit",
      .run =
          [](const psx::game::DebugCall &call) {
            if (!MissionWarp::legal(call.core)) {
              call.reply = "Vaughan dies only in play";
              return;
            }
            psx::cpu::callGuestNow(
                call.core, "c12::DebugMenu", kPlayerDieAddress, call.core.mem_r32(kPlayerPointerAddress), 0u);
            call.reply = "ok: dying";
          },
  });
  verb({
      .name = "weapons",
      .summary = "Vaughan carries every weapon, each with a pickup's ammunition and its second attack",
      .run =
          [](const psx::game::DebugCall &call) {
            for (std::uint32_t weapon = 0; weapon < kWeapons; ++weapon) {
              psx::cpu::callGuestNow(call.core, "c12::DebugMenu", kWeaponGiveAddress, weapon, 0u);
              const std::uint32_t record = kWeaponRecordsAddress + kWeaponRecordBytes * weapon;
              const std::uint32_t item = call.core.mem_r16(record + kWeaponRecordItem);
              call.core.mem_w16(kInventoryItemsAddress + kInventoryItemBytes * item + kInventoryItemCharge,
                                kSecondAttackCharged);
            }
            call.reply = "all weapons carried";
          },
  });
  verb({
      .name = "skip",
      .summary = "ends the load page or the cinema, as its button does",
      .run =
          [](const psx::game::DebugCall &call) {
            call.reply = SceneVerbs::skip(call.core);
          },
  });
  verb({
      .name = "vaughan",
      .summary = "what is up (menu, page, cinema or play), and where Vaughan is and what he does",
      .run =
          [](const psx::game::DebugCall &call) {
            call.reply = SceneVerbs::state(call.core);
          },
  });
  constexpr std::int64_t kWorldEdge = 32767;
  const auto axis = [](std::string_view name) {
    return psx::game::DebugParam::integer(name, -kWorldEdge, kWorldEdge);
  };
  verb({
      .name = "place",
      .summary = "stands Vaughan at a point, facing a yaw (4096 a turn)",
      .params = {axis("x"), axis("y"), axis("z"), psx::game::DebugParam::integer("yaw", 0, 4095).orAbsent()},
      .run =
          [](const psx::game::DebugCall &call) {
            call.reply = SceneVerbs::place(call.core, call.values);
          },
  });
  verb({
      .name = "gun",
      .summary = "takes the section's mounted gun",
      .run =
          [](const psx::game::DebugCall &call) {
            call.reply = SceneVerbs::gun(call.core);
          },
  });
  verb({
      .name = "look",
      .summary = "turns the third-person shooter's crosshair to a point",
      .params = {axis("x"), axis("y"), axis("z")},
      .run =
          [](const psx::game::DebugCall &call) {
            call.reply = SceneVerbs::look(call.core, call.values);
          },
  });
}

} // namespace c12
