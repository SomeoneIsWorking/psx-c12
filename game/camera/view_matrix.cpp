#include "camera/view_matrix.h"

#include "core.h"

#include <cmath>

namespace c12 {
namespace {

constexpr double kOne = 4096.0;

} // namespace

void writeView(Core &core, std::uint32_t matrix, const ViewAngles &view) {
  for (const auto &row : viewAxes(view)) {
    for (const double value : row) {
      core.mem_w16(matrix, static_cast<std::uint16_t>(static_cast<std::int16_t>(std::lround(value * kOne))));
      matrix += 2u;
    }
  }
}

ViewAngles readView(Core &core, std::uint32_t matrix) {
  const double x = core.mem_r16s(matrix + 4u);
  const double y = core.mem_r16s(matrix + 10u);
  const double z = core.mem_r16s(matrix + 16u);
  return psx::shoulder::viewAlong({x, y, z});
}

} // namespace c12
