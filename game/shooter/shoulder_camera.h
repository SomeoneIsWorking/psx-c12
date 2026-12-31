// shoulder_camera.h — the shooter's camera: over Vaughan's right shoulder, closer while he aims, never behind a wall.
#pragma once

#include "camera/view_matrix.h"
#include "shoulder/shoulder_rig.h"

#include <lucent/rotation.h>

#include <cstdint>

class Core;

namespace c12 {

class ShoulderCamera {
public:
  // From the guest's camera, over a few ticks, or at once.
  void arrive(bool eased);
  // The next place starts beside him as if the camera had always been there.
  void forget();
  // Writes the main camera's source transform for `player`, after the tick's movement. `controller` is the guest's own
  // camera, which goes on underneath.
  void place(Core &core, std::uint32_t player, std::uint32_t controller, const ViewAngles &view, bool aiming);
  // A camera shake the guest added to the source this tick, which `place` puts back.
  void shake(const lucent::rotation::Vector3 &offset);

  // Where the view turns about: his head.
  [[nodiscard]] const lucent::rotation::Vector3 &pivot() const {
    return rig_.pivot();
  }
  [[nodiscard]] const lucent::rotation::Vector3 &eye() const {
    return eye_;
  }
  [[nodiscard]] double eyeHeight() const {
    return rig_.eyeHeight();
  }
  // 0 to 1: how far the closer view is in.
  [[nodiscard]] double aimShare() const {
    return aimShare_;
  }

private:
  void followHead(Core &core, std::uint32_t player);

  psx::shoulder::ShoulderRig rig_;
  lucent::rotation::Vector3 eye_{};
  lucent::rotation::Vector3 shake_{};
  double aimShare_ = 0.0;
  int arrival_ = 0; // ticks left of the way from the guest's camera
};

} // namespace c12
