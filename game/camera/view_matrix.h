// view_matrix.h — a camera's yaw and pitch (psxport's shoulder/view_angles.h) as the guest's camera MATRIX and back.
#pragma once

#include "shoulder/view_angles.h"

#include <cstdint>

class Core;

namespace c12 {

using psx::shoulder::kRadiansPerUnit;
using psx::shoulder::kUnitsPerTurn;
using psx::shoulder::turnBetween;
using psx::shoulder::ViewAngles;
using psx::shoulder::viewAxes;

// The view's axes in the guest's 4.12 rows.
void writeView(Core &core, std::uint32_t matrix, const ViewAngles &view);
// Where the camera of the guest's matrix looks.
ViewAngles readView(Core &core, std::uint32_t matrix);

} // namespace c12
