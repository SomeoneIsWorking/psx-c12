#include "frontend/text_slot.h"

#include "core.h"
#include "facts/title_facts.h"

namespace c12 {
namespace {

// Slots from 0x14E on hold the pages' own texts.
constexpr std::uint32_t kTableEnd = 0x14Eu;

constexpr std::uint32_t slotAddress(std::uint32_t id) {
  return kTextTableAddress + id * 4u;
}

// An unfilled slot is 0 at boot and points at the game's empty string once a mission's texts were unloaded.
bool filled(Core &core, std::uint32_t id) {
  const std::uint32_t text = core.mem_r32(slotAddress(id));
  return text != 0u && core.mem_r8(text) != 0u;
}

} // namespace

bool TextSlot::show(Core &core, std::uint32_t storage, std::string_view text) {
  while (core.mem_r32(slotAddress(id_)) != storage && filled(core, id_)) {
    if (++id_ == kTableEnd) {
      id_ = first_;
      return false;
    }
  }
  const std::uint32_t slot = slotAddress(id_);
  if (core.mem_r32(slot) != storage) {
    unfilled_ = core.mem_r32(slot);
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
  const std::uint32_t slot = slotAddress(id_);
  if (label_ != 0u && core.mem_r32(slot) == label_) {
    core.mem_w32(slot, unfilled_);
  }
  label_ = 0u;
}

} // namespace c12
