#include "render/prompt_icons.h"

#include "core.h"
#include "facts/title_facts.h"
#include "host_input.h"

#include <algorithm>

namespace c12 {
namespace {

using namespace psx::input;

// The texture records of the pad buttons (the decomp's note at g_WorldAttributeTable).
struct ButtonSprite {
  std::uint32_t number;
  std::uint16_t button;
};
constexpr std::array kButtons{
    ButtonSprite{0x5Au, kButtonCross},
    ButtonSprite{0x5Bu, kButtonTriangle},
    ButtonSprite{0x5Cu, kButtonCircle},
    ButtonSprite{0x5Du, kButtonSquare},
    ButtonSprite{0x5Eu, kButtonCross},
    ButtonSprite{0x5Fu, kButtonTriangle},
    ButtonSprite{0x60u, kButtonCircle},
    ButtonSprite{0x61u, kButtonSquare},
    ButtonSprite{0x62u, kButtonL1},
    ButtonSprite{0x63u, kButtonL2},
    ButtonSprite{0x64u, kButtonR1},
    ButtonSprite{0x65u, kButtonR2},
};

} // namespace

std::span<const psx::present::OutlineFont> PromptIcons::fonts(Core &core) {
  core_ = &core;
  icons_.clear();
  fonts_.clear();
  for (std::vector<psx::present::OutlineGlyph> &glyphs : glyphs_) {
    glyphs.clear();
  }
  const std::uint32_t sprites = core.mem_r32(kWorldAttributeTableAddress);
  if (sprites == 0u) {
    return {};
  }
  for (const ButtonSprite &sprite : kButtons) {
    const std::uint32_t record = core.mem_r32(sprites + sprite.number * 4u);
    if (record == 0u) {
      continue;
    }
    psx::gpu::TexPage page = psx::gpu::decodeTexPage(core.mem_r16(record + 0xAu));
    page.blend = 0;
    if (page.depth != psx::gpu::TexDepth::Indexed4) {
      continue;
    }
    const auto at = std::ranges::find_if(fonts_, [&page](const psx::present::OutlineFont &font) {
      return font.page.x == page.x && font.page.y == page.y;
    });
    const auto font = static_cast<std::size_t>(at - fonts_.begin());
    if (font == glyphs_.size()) {
      continue;
    }
    if (at == fonts_.end()) {
      fonts_.push_back({.page = page, .textFace = "FiraSans-Regular.ttf", .symbolFace = "FiraSans-Regular.ttf"});
    }
    glyphs_[font].push_back({.u = core.mem_r8(record + 4u),
                             .v = core.mem_r8(record + 5u),
                             .width = core.mem_r8(record + 2u),
                             .height = core.mem_r8(record + 3u),
                             .face = psx::present::OutlineFace::Prompt,
                             .button = sprite.button,
                             .padArt = true});
    icons_.push_back({.texel = core.mem_r32(record + 4u), .font = static_cast<std::uint8_t>(font)});
  }
  for (std::size_t font = 0; font < fonts_.size(); ++font) {
    fonts_[font].glyphs = glyphs_[font];
  }
  return fonts_;
}

// Story text draws an icon as a flat textured quad (GP0 2Ch to 2Fh), the menus and the cinemas as a sprite behind its
// texture page word (E1h, then 64h to 67h). Both hold the texel two words past the command.
std::optional<std::uint8_t> PromptIcons::glyphFont(std::uint32_t packet) const {
  if (core_ == nullptr) {
    return std::nullopt;
  }
  constexpr std::uint32_t kPageCommand = 0xE1u;
  std::uint32_t command = packet + 4u;
  if ((core_->mem_r32(command) >> 24) == kPageCommand) {
    command += 4u;
  }
  const std::uint32_t shape = core_->mem_r32(command) >> 26;
  if (shape != 0x2Cu >> 2 && shape != 0x64u >> 2) {
    return std::nullopt;
  }
  const auto at = std::ranges::find(icons_, core_->mem_r32(command + 8u), &Icon::texel);
  return at == icons_.end() ? std::nullopt : std::optional(at->font);
}

} // namespace c12
