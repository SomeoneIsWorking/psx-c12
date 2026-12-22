// text_slot.h — a text table slot no game text fills, lent to a label of the port's while the front end runs.
#pragma once

#include <cstdint>
#include <string_view>

class Core;

namespace c12 {

class TextSlot {
public:
  explicit constexpr TextSlot(std::uint32_t id) : id_(id) {
  }
  // The id a menu item names the label by.
  std::uint32_t id() const {
    return id_;
  }
  // Writes `text` at `storage` and points the slot at it; false when a game text holds the slot. The front end reloads
  // its texts with the language, so a label is put back each frame it shows.
  bool show(Core &core, std::uint32_t storage, std::string_view text);
  // What the slot held before the label, unless the game has filled it since.
  void restore(Core &core);

private:
  std::uint32_t id_;
  std::uint32_t label_ = 0;
  std::uint32_t unfilled_ = 0;
};

} // namespace c12
