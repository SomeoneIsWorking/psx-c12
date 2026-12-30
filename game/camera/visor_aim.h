// visor_aim.h — the visor's aim on the left stick, the d-pad and the mouse, and a mounted gun's on the mouse and the
// right stick.
//
// VisorAim_Update turns the view by half the angle the crosshair is pushed off the centre. Retail pushes it by the
// fourth power of a 32-step stick curve, so most of the stick's travel does nothing and the rest is near full speed,
// in whole angle units. Here the turn follows the deflection past a small dead zone, squared, up to retail's top
// speed, and the view keeps the fraction of a unit. A held d-pad direction gathers speed over half a second, so a tap
// is a small turn. The exit stays the guest's.
//
// On a mounted gun the guest's own update runs, with the left stick and the d-pad; the mouse and the right stick turn
// its angles before it, within the gun's limits.
#pragma once

#include <cstdint>

class Core;
class Game;

namespace c12 {

class VisorAim {
public:
  static void registerOverrides(Game &game);

private:
  struct Axis {
    double angle = 0.0; // guest angle units, 4096 a turn
    double rate = 0.0;  // units a tick

    // Takes the guest's own angle and rate when they are not what this axis last wrote.
    void adopt(std::int32_t guestAngle, std::int32_t guestRate);
    // Towards `wanted`, growing at most `step`.
    void turn(double wanted, double step);
    std::int32_t whole() const;
  };

  static void updateOverride(Core *core);
  static bool ownsTick(Core &core);
  void update(Core &core);
  void updateGun(Core &core);

  Axis yaw_;
  Axis pitch_;
};

} // namespace c12
