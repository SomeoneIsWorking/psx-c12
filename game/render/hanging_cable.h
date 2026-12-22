// hanging_cable.h — the hanging cables a mission module draws, over the whole widened picture.
//
// Cable_Draw projects the cable's points and draws one quad from each to the next, dropping a quad whose two points
// both lie past the same edge of the 512 x 240 screen: beside a widened picture's 4:3 centre every piece vanished. The
// function is linked into the mission module, so its address is found by its opening words once a module is resident.
#pragma once

#include "image_identity.h"

#include <array>
#include <cstdint>
#include <optional>

class Core;

namespace c12 {

class HangingCable {
public:
  // At a frame start: owns the cable drawer of the module now resident.
  void frameStart(Core &core);

private:
  static constexpr std::uint32_t kHeaderWords = 8;

  // The module last searched: its buffer, its image and its header, which no two modules share.
  struct Module {
    std::uint32_t base = 0;
    psx::cpu::ImageIdentity image;
    std::array<std::uint32_t, kHeaderWords> header{};

    friend bool operator==(const Module &, const Module &) = default;
  };

  std::optional<Module> searched_;
  std::uint32_t drawer_ = 0;
};

} // namespace c12
