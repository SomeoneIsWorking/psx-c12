#include "replay/matrix_sample.h"

#include "core.h"
#include "guest_redraw.h"

namespace c12 {

MatrixSample MatrixSample::read(Core &core, std::uint32_t address) {
  MatrixSample sample{.address = address};
  for (std::uint32_t i = 0; i < sample.words.size(); ++i) {
    sample.words[i] = core.mem_r32(address + 4u * i);
  }
  return sample;
}

MatrixSample::Words MatrixSample::blended(const MatrixSample &from, float t) const {
  static constexpr psx::present::TransformRule kRule;
  Words out{};
  kRule.blend({.address = address, .from = from.words, .to = words}, t, out);
  return out;
}

void MatrixSample::write(psx::present::GuestRedraw &redraw, const Words &shown) const {
  for (std::uint32_t i = 0; i < shown.size(); ++i) {
    redraw.writeWord(address + 4u * i, shown[i]);
  }
}

void MatrixSample::writeBlended(psx::present::GuestRedraw &redraw, const MatrixSample &from, float t) const {
  write(redraw, blended(from, t));
}

} // namespace c12
