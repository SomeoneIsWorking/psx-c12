// shooter_walk.h — Vaughan's movement in the shooter mode: relative to the view, with his torso always on the aim.
#pragma once

#include <cstdint>

class Core;

namespace c12 {

// The guest's own lock-on strafe (Player_Move with its strafe argument) moves him: the legs go the way he moves, or
// backwards, and the torso twists to the aim point. Retail strafes at one slow pace; here the stick sets the pace, and
// ahead at a full push he runs, with the guest's run.
class ShooterWalk {
public:
  // The body of the Player_Move override; `yaw` is the view's.
  void move(Core &core, std::uint32_t player, double yaw, bool aiming);
  void rest();

private:
  double pace_ = 0.0; // the body's speed at the last tick
};

} // namespace c12
