// prompt_icons.h - the pad buttons in the game's texts and prompts, drawn as the key or button the player has set.
#pragma once

#include "outline_text.h"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

class Core;

namespace c12 {

class PromptIcons final : public psx::present::OutlineGlyphs {
public:
  // The button sprites where the level's textures hold them now, one font for each texture page.
  std::span<const psx::present::OutlineFont> fonts(Core &core);
  [[nodiscard]] std::optional<std::uint8_t> glyphFont(std::uint32_t packet) const override;

private:
  struct Icon {
    std::uint32_t texel = 0; // its corner's u, v and CLUT, as its packet's first texture word
    std::uint8_t font = 0;
  };

  Core *core_ = nullptr;
  std::vector<Icon> icons_;
  std::array<std::vector<psx::present::OutlineGlyph>, psx::present::kMaxOutlineFonts> glyphs_;
  std::vector<psx::present::OutlineFont> fonts_;
};

} // namespace c12
