// shooter_aim.h — what stands under the crosshair, and the game's shots sent there.
#pragma once

#include "camera/view_matrix.h"

#include <lucent/rotation.h>

#include <cstdint>

class Core;

namespace c12 {

class ShoulderCamera;

class ShooterAim {
public:
  // After the camera is placed: the first thing a shot would meet on the ray through the crosshair, from level with
  // Vaughan on. The next tick's shots go there, which is what the player saw.
  void look(Core &core, std::uint32_t player, const ShoulderCamera &camera, const ViewAngles &view);
  void rest();

  // Targeting_Update's work: the aim point his torso turns to, and an enemy under the crosshair as the found target,
  // which the guest marks with its health.
  void target(Core &core, std::uint32_t targeting, const ViewAngles &view) const;
  // The guest's lock-on finds nothing until its next update.
  static void release(Core &core, std::uint32_t player);
  // After Weapon_Place: turns the gun of `player` to the point under the crosshair, as the visor does. A blade stays
  // with the hand that swings it.
  void turnWeapon(Core &core, std::uint32_t player) const;
  // After Player_SelectAnimation: a gun fired on the run is held up as it is by a standing man.
  static void raiseWeapon(Core &core, std::uint32_t player, std::uint32_t entries, std::uint32_t count);

  [[nodiscard]] const lucent::rotation::Vector3 &point() const {
    return point_;
  }
  // How far along the crosshair's ray, from the eye, it leaves Vaughan behind.
  [[nodiscard]] double start() const {
    return start_;
  }
  // The enemy under the crosshair, or 0.
  [[nodiscard]] std::uint32_t enemy() const {
    return enemy_;
  }

private:
  lucent::rotation::Vector3 eye_{};
  lucent::rotation::Vector3 point_{};
  double reach_ = 0.0; // from the eye to the point, but never nearer than a body turns to calmly
  double height_ = 0.0;
  double start_ = 0.0;
  std::uint32_t enemy_ = 0;
};

} // namespace c12
