#include "camera/steady_place.h"

#include <cmath>
#include <cstddef>
#include <limits>

namespace c12 {

using lucent::rotation::Matrix3;
using lucent::rotation::Vector3;

Vector3 seenFrom(const Matrix3 &axes, const Vector3 &point, const Vector3 &camera) {
  Vector3 out{};
  for (std::size_t column = 0; column < out.size(); ++column) {
    for (std::size_t row = 0; row < camera.size(); ++row) {
      out[column] += axes[row][column] * (point[row] - camera[row]);
    }
  }
  return out;
}

Vector3 steadiestPlace(const Matrix3 &axes, const Vector3 &lookAt, const Vector3 &exact) {
  const Vector3 wanted = seenFrom(axes, lookAt, exact);
  Vector3 best = exact;
  double least = std::numeric_limits<double>::max();
  for (unsigned corner = 0; corner < 8u; ++corner) {
    Vector3 candidate{};
    for (std::size_t axis = 0; axis < candidate.size(); ++axis) {
      candidate[axis] = std::floor(exact[axis]) + ((corner >> axis) & 1u);
    }
    const Vector3 at = seenFrom(axes, lookAt, candidate);
    const double aside = std::hypot(at[0] - wanted[0], at[1] - wanted[1]);
    if (aside < least) {
      least = aside;
      best = candidate;
    }
  }
  return best;
}

} // namespace c12
