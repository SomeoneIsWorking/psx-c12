#include "camera/view_matrix.h"

#include "core.h"

#include <algorithm>
#include <cmath>

namespace c12 {
namespace {

constexpr double kOne = 4096.0;

} // namespace

lucent::rotation::Matrix3 viewAxes(const ViewAngles &view) {
  const double sy = std::sin(view.yaw * kRadiansPerUnit);
  const double cy = std::cos(view.yaw * kRadiansPerUnit);
  const double sx = std::sin(view.pitch * kRadiansPerUnit);
  const double cx = std::cos(view.pitch * kRadiansPerUnit);
  return {{{cy, sy * sx, sy * cx}, {0.0, cx, -sx}, {-sy, cy * sx, cy * cx}}};
}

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
  return {.yaw = std::atan2(x, z) / kRadiansPerUnit, .pitch = std::atan2(-y, std::hypot(x, z)) / kRadiansPerUnit};
}

double turnBetween(double from, double to) {
  return std::remainder(to - from, kUnitsPerTurn);
}

} // namespace c12
