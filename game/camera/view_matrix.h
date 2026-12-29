// view_matrix.h — a camera's world rotation from its yaw and pitch, as the guest's RotY * RotX: its columns are the
// view's right, down and forward. 4096 angle units a turn; a positive pitch looks up.
#pragma once

#include <lucent/rotation.h>

#include <cstdint>
#include <numbers>

class Core;

namespace c12 {

inline constexpr double kRadiansPerUnit = std::numbers::pi / 2048.0;
inline constexpr double kUnitsPerTurn = 4096.0;

struct ViewAngles {
  double yaw = 0.0;
  double pitch = 0.0;
};

lucent::rotation::Matrix3 viewAxes(const ViewAngles &view);
// The same in the guest's 4.12 rows.
void writeView(Core &core, std::uint32_t matrix, const ViewAngles &view);
// Where the camera of the guest's matrix looks.
ViewAngles readView(Core &core, std::uint32_t matrix);
// The turn from one angle to another, within half a turn either way.
double turnBetween(double from, double to);

} // namespace c12
