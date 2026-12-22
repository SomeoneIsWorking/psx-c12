#include "frontend/port_options.h"

#include "facts/title_facts.h"
#include "title/enhancements.h"

#include "core.h"
#include "game.h"
#include "guest_call.h"
#include "title_settings.h"

#include <lucent/log.h>

#include <algorithm>
#include <cctype>
#include <span>
#include <string>

namespace c12 {
namespace {

// Two unused items hold one label.
constexpr std::uint32_t kLabelItems = 2;
constexpr std::uint32_t kLabelBytes = kLabelItems * kMenuItemStride;

// The menu font has capitals only for its rows.
std::string rowText(const psx::game::TitleIntSetting &setting) {
  std::string text = std::string(setting.label) + " " + setting.text();
  std::ranges::transform(text, text.begin(), [](unsigned char c) {
    return static_cast<char>(std::toupper(c));
  });
  return text.substr(0, kLabelBytes - 1u);
}

// The front end is between turns, inside its VSync: the sound call leaves its registers as they were.
void moveSound(Core &core) {
  const R3000 saved = *static_cast<R3000 *>(&core);
  core.mem_w32(saved.r[29] - 0x18u + 0x10u, 0u);
  core.r[29] = saved.r[29] - 0x18u;
  psx::cpu::callGuestNow(core, "c12::PortOptions", kSoundPlayAddress, kMenuMoveSoundAddress, 0u, 0u, 0u);
  *static_cast<R3000 *>(&core) = saved;
}

} // namespace

bool PortOptions::show(Core &core, std::uint32_t menu) {
  const std::span<const psx::game::TitleIntSetting> settings = titleIntSettings();
  for (std::size_t row = 0; row < kRows; ++row) {
    const auto index = static_cast<std::uint32_t>(row);
    const std::uint32_t storage =
        menu + kMenuItems + (kRetailOptionsMenuCount + kRows + index * kLabelItems) * kMenuItemStride;
    if (!labels_[row].show(core, storage, rowText(settings[row]))) {
      lucent::error("c12-options", "text slot 0x{:x} is in use; no port rows", labels_[row].id());
      return false;
    }
    const std::uint32_t item = menu + kMenuItems + (kRetailOptionsMenuCount + index) * kMenuItemStride;
    core.mem_w32(item, labels_[row].id());
    core.mem_w32(item + kMenuItemNext, kFrontEndStateOptions);
    core.mem_w32(item + kMenuItemEnabled, 1u);
  }
  core.mem_w32(menu + kMenuCount, kRetailOptionsMenuCount + kRows);
  return true;
}

void PortOptions::step(Core &core, std::uint32_t menu) {
  const std::uint32_t cursor = core.mem_r32(menu);
  if (cursor < kRetailOptionsMenuCount || cursor >= kRetailOptionsMenuCount + kRows) {
    return;
  }
  const std::uint32_t pressed = core.mem_r32(kPressedButtonsAddress);
  const psx::game::TitleIntSetting &setting = titleIntSettings()[cursor - kRetailOptionsMenuCount];
  const long value = setting.range.clamp(setting.var->get());
  long next = value;
  if ((pressed & kConfirmButtons) != 0u) {
    next = setting.range.cycled(value);
  } else if ((pressed & (kPressedLeft | kPressedRight)) != 0u) {
    next = setting.range.stepped(value, (pressed & kPressedRight) != 0u ? 1 : -1);
    if (next != value) {
      moveSound(core);
    }
  }
  if (next == value) {
    return;
  }
  setting.var->set(next, psx::config::Layer::Value);
  core.game->mods.save();
  lucent::info("c12-options", "{} {}", setting.id, setting.text());
}

void PortOptions::frameStart(Core &core) {
  if (core.mem_r32(kSceneStateAddress) != kSceneStateFrontEnd) {
    std::ranges::for_each(labels_, [&core](TextSlot &label) {
      label.restore(core);
    });
    raise(core, 0, false);
    wasUp_ = false;
    return;
  }
  const std::uint32_t module = core.mem_r32(kModuleSlotAddress);
  if (core.pc != module + kFrontEndFrameVSyncReturn) {
    return;
  }
  const bool up = core.mem_r32(module + kFrontEndState) == kFrontEndStateOptions;
  const std::uint32_t menu = module + kFrontEndOptionsMenu;
  if (up) {
    if (wasUp_) {
      step(core, menu);
    }
    show(core, menu);
  }
  raise(core, module, up);
  wasUp_ = up;
}

void PortOptions::raise(Core &core, std::uint32_t module, bool up) {
  if (up == (raised_ != 0)) {
    return;
  }
  if (!up) {
    psx::cpu::removeNativeOverride(core, raised_);
    raised_ = 0;
    return;
  }
  const std::uint32_t draw = module + kFrontEndMenuDraw;
  if (psx::cpu::tryInstallNativeOverride(core, draw, "c12::PortOptions::drawRaised", drawRaised)) {
    raised_ = draw;
  }
}

void PortOptions::drawRaised(Core *host) {
  Core &core = *host;
  const std::uint32_t entry = core.active_native_address;
  const std::uint32_t module = entry - kFrontEndMenuDraw;
  constexpr auto kRise = static_cast<std::uint16_t>(static_cast<std::int32_t>(kRows) * kMenuRowHeight);
  const std::uint16_t top = core.mem_r16(module + kFrontEndMenuTop);
  const std::uint32_t backing = core.mem_r32(kPacketCursorAddress);
  core.mem_w16(module + kFrontEndMenuTop, static_cast<std::uint16_t>(top - kRise));
  core.mem_w16(module + kFrontEndTextY, static_cast<std::uint16_t>(top - kRise));
  const bool returned = psx::cpu::callOriginalOrPropagate(core, entry);
  core.mem_w16(module + kFrontEndMenuTop, top);
  core.mem_w16(module + kFrontEndTextY, top);
  if (returned) {
    core.mem_w16(backing + kMenuBackingY, static_cast<std::uint16_t>(core.mem_r16(backing + kMenuBackingY) - kRise));
  }
}

} // namespace c12
