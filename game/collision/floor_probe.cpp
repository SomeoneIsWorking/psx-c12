#include "collision/floor_probe.h"

#include "core.h"
#include "facts/title_facts.h"
#include "game.h"
#include "gte_control.h"
#include "native_dispatch.h"

#include <lucent/rotation.h>

#include <array>
#include <cmath>
#include <cstdint>
#include <optional>

namespace c12 {
namespace {

using Vector = lucent::rotation::Vector3;
using Matrix = lucent::rotation::Matrix3;

constexpr std::uint32_t kV0 = 2;
constexpr std::uint32_t kA0 = 4;
constexpr std::uint32_t kStackPointer = 29;
// Bounds_BoxRay(box, matrix, end, start, hit, normal, flags): the last three on the stack.
constexpr std::uint32_t kHitArgument = 0x10;
constexpr std::uint32_t kFlagsArgument = 0x18;
constexpr std::uint32_t kStartIsDirection = 0x2;
constexpr std::uint32_t kRayHit = 0x2;
// A step of the 12000-unit ray, and the units its rounding adds.
constexpr double kHitError = 5.0;
// A face steeper than this is a wall to a vertical ray.
constexpr double kLeastRise = 0.05;

Vector halves(Core &core, std::uint32_t address) {
  Vector out{};
  for (std::uint32_t axis = 0; axis < out.size(); ++axis) {
    out[axis] = core.mem_r16s(address + 2u * axis);
  }
  return out;
}

Matrix rotationAt(Core &core, std::uint32_t address) {
  psx::gte::RotationWords words{};
  for (std::uint32_t i = 0; i < words.size(); ++i) {
    words[i] = core.mem_r32(address + 4u * i);
  }
  return psx::present::rotationMatrix(words);
}

Matrix product(const Matrix &a, const Matrix &b) {
  Matrix out{};
  for (std::size_t row = 0; row < 3; ++row) {
    for (std::size_t column = 0; column < 3; ++column) {
      for (std::size_t i = 0; i < 3; ++i) {
        out[row][column] += a[row][i] * b[i][column];
      }
    }
  }
  return out;
}

// The height at which the vertical through `at` meets the face of the box nearest the hit the guest found.
std::optional<double> faceHeight(Core &core, std::uint32_t box, std::uint32_t matrix, const Vector &at) {
  Matrix axes = rotationAt(core, matrix);
  if (const std::uint32_t own = core.mem_r32(box + kBoxMatrix); own != 0u) {
    axes = product(axes, rotationAt(core, own));
  }
  const Vector offset = halves(core, box + kBoxCentre);
  Vector centre{};
  for (std::uint32_t axis = 0; axis < 3; ++axis) {
    centre[axis] = core.mem_r16s(matrix + kMatrixTranslation + 4u * axis) + axes[axis][0] * offset[0] +
                   axes[axis][1] * offset[1] + axes[axis][2] * offset[2];
  }
  std::optional<double> nearest;
  for (std::uint32_t axis = 0; axis < 3; ++axis) {
    const double rise = axes[1][axis];
    if (std::abs(rise) < kLeastRise) {
      continue;
    }
    const double reach = core.mem_r16(box + kBoxExtents + 2u * axis) >> 1;
    const double across = axes[0][axis] * (at[0] - centre[0]) + axes[2][axis] * (at[2] - centre[2]);
    for (const double face : {-reach, reach}) {
      const double height = centre[1] + (face - across) / rise;
      if (std::abs(height - at[1]) < std::abs(nearest.value_or(at[1] + kHitError) - at[1])) {
        nearest = height;
      }
    }
  }
  return nearest;
}

void boxRay(Core *host) {
  Core &core = *host;
  const std::uint32_t box = core.r[kA0];
  const std::uint32_t matrix = core.r[kA0 + 1u];
  const Vector end = halves(core, core.r[kA0 + 2u]);
  const std::uint32_t startAddress = core.r[kA0 + 3u];
  const std::uint32_t hit = core.mem_r32(core.r[kStackPointer] + kHitArgument);
  const std::uint32_t flags = core.mem_r32(core.r[kStackPointer] + kFlagsArgument);
  const Vector start = halves(core, startAddress);
  psx::cpu::callOriginalToReturn(
      core, kBoundsBoxRayAddress, psx::cpu::ExecutionBudget::currentTurn(core), "c12 box ray");
  if ((core.r[kV0] & kRayHit) == 0u || (flags & kStartIsDirection) != 0u || start[0] != end[0] || start[2] != end[2]) {
    return;
  }
  if (const std::optional<double> height = faceHeight(core, box, matrix, halves(core, hit))) {
    core.mem_w16(hit + 2u, static_cast<std::uint16_t>(static_cast<std::int16_t>(std::floor(*height))));
  }
}

} // namespace

void installFloorProbe(Game &game) {
  psx::cpu::installNativeOverride(game.core, kBoundsBoxRayAddress, "c12::FloorProbe", boxRay);
}

} // namespace c12
