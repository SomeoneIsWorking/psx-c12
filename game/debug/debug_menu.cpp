#include "debug/debug_menu.h"

#include "core.h"
#include "debug/mission_warp.h"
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
                       : "a warp is legal only in play, with no pause view or leave request";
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
      .summary = "Vaughan carries every weapon, each with a pickup's ammunition",
      .run =
          [](const psx::game::DebugCall &call) {
            for (std::uint32_t weapon = 0; weapon < kWeapons; ++weapon) {
              psx::cpu::callGuestNow(call.core, "c12::DebugMenu", kWeaponGiveAddress, weapon, 0u);
            }
            call.reply = "all weapons carried";
          },
  });
}

} // namespace c12
