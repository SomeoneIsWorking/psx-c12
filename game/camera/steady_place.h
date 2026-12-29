// steady_place.h — where a camera stands in the guest's whole units with what it looks at still in the view.
#pragma once

#include <lucent/rotation.h>

namespace c12 {

// `point` from a camera at `camera`, in the camera's axes (the matrix's columns).
lucent::rotation::Vector3 seenFrom(const lucent::rotation::Matrix3 &axes,
                                   const lucent::rotation::Vector3 &point,
                                   const lucent::rotation::Vector3 &camera);

// Half a unit aside is a pixel or more of a big picture: of the whole places round `exact`, the one that moves `lookAt`
// least across the view.
lucent::rotation::Vector3 steadiestPlace(const lucent::rotation::Matrix3 &axes,
                                         const lucent::rotation::Vector3 &lookAt,
                                         const lucent::rotation::Vector3 &exact);

} // namespace c12
