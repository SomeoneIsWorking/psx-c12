#include "frontend/text_slot.h"

#include "core.h"
#include "facts/title_facts.h"

namespace c12 {

bool TextSlot::show(Core &core, std::uint32_t storage, std::string_view text) {
  const std::uint32_t slot = kTextTableAddress + id_ * 4u;
  const std::uint32_t held = core.mem_r32(slot);
  if (held != storage) {
    // An unfilled slot is 0 at boot and points at the game's empty string once a mission's texts were unloaded.
    if (held != 0u && core.mem_r8(held) != 0u) {
      return false;
    }
    unfilled_ = held;
    core.mem_w32(slot, storage);
  }
  label_ = storage;
  for (std::uint32_t i = 0; i < text.size(); ++i) {
    core.mem_w8(storage + i, static_cast<std::uint8_t>(text[i]));
  }
  core.mem_w8(storage + static_cast<std::uint32_t>(text.size()), 0u);
  return true;
}

void TextSlot::restore(Core &core) {
  const std::uint32_t slot = kTextTableAddress + id_ * 4u;
  if (label_ != 0u && core.mem_r32(slot) == label_) {
    core.mem_w32(slot, unfilled_);
  }
  label_ = 0u;
}

} // namespace c12
