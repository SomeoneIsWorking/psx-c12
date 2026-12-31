// shooter_mode.h — C-12 as a third-person shooter: who has the camera and the controls, tick by tick (plan 0009).
//
// With the setting on, the mode has them while the game's camera follows Vaughan and he is on his feet, also where a
// zone fixes that camera's angles. Cinemas, scripted cameras, climbing, pushing, the visor and mounted guns keep the
// game's camera and controls: the view eases over from the game's when the mode takes over and back when it lets go,
// and carries into the visor and out of it. The guest's own follow camera runs on underneath with the mode's angles,
// so it is already right when it is needed. With the setting off nothing here does anything.
#pragma once

#include "camera/view_matrix.h"
#include "shooter/near_fade.h"
#include "shooter/shooter_aim.h"
#include "shooter/shooter_walk.h"
#include "shooter/shoulder_camera.h"
#include "shooter/visor_key.h"
#include "shoulder/shoulder_look.h"

#include <lucent/rotation.h>

#include <cstdint>
#include <optional>

class Core;
class Game;

namespace c12 {

class ShooterMode {
public:
  static void registerOverrides(Game &game);

  // After Pad_Scan, the start of a tick: takes or leaves the controls, and turns the view.
  void afterScan(Core &core);
  // In Camera_ManualInput's place, which the guest runs only where the stick may turn its camera. False leaves the
  // camera to it.
  bool leadCamera(Core &core, std::uint32_t controller);
  // Before VisorAim_Update: the visor goes up looking where the shooter looked.
  void handToVisor(Core &core);

  // Where the view turns about while the mode has it.
  [[nodiscard]] std::optional<lucent::rotation::Vector3> pivot() const;
  // How far before the camera the crosshair's ray is past him.
  [[nodiscard]] double targetsFrom() const {
    return aim_.start();
  }
  // For the debug menu: turns the view so the crosshair lies on `point` as seen from where the camera is now.
  bool lookAt(const lucent::rotation::Vector3 &point);
  [[nodiscard]] std::uint32_t enemy() const {
    return owns_ ? aim_.enemy() : 0u;
  }
  [[nodiscard]] const NearFade &nearFade() const {
    return nearFade_;
  }

private:
  static void playerMoveOverride(Core *core);
  static void targetingOverride(Core *core);
  static void targetOverride(Core *core);
  static void weaponPlaceOverride(Core *core);
  static void fireBeamOverride(Core *core);
  static void fireSalvoOverride(Core *core);
  static void cameraShakeOverride(Core *core);
  static void collectCellsOverride(Core *core);
  static void hudDrawOverride(Core *core);
  static void targetingDrawOverride(Core *core);
  template <std::uint32_t Address> static void findHoldOverride(Core *core);
  static void updateSightOverride(Core *core);
  static void selectAnimationOverride(Core *core);

  // Vaughan is on his feet, in play and without the visor.
  static bool playable(Core &core);
  // The guest's camera that follows him, or 0.
  static std::uint32_t follower(Core &core);
  void takeFromGuest(Core &core);
  void take(Core &core, const ViewAngles &view, bool eased);
  void leave(Core &core, bool eased);
  // Once the objects have moved: places the camera, or eases it back to the guest's.
  void placeView(Core &core);
  void easeBack(Core &core);
  static void steerPush(Core &core);
  void placeSight(Core &core);
  void hideStraySpot(Core &core, std::uint32_t spot) const;

  ShoulderCamera camera_;
  NearFade nearFade_;
  ShooterAim aim_;
  ShooterWalk walk_;
  psx::shoulder::ShoulderLook look_;
  VisorKey visorKey_;
  ViewAngles view_;
  std::uint32_t beamTarget_ = 0; // stands in for a target object while the beam starts
  int fixedTicks_ = 0;           // since the stick could last turn the guest's camera
  int returning_ = 0;            // ticks left of the turn back to the guest's view
  bool owns_ = false;
  bool aiming_ = false;
  bool levelling_ = false; // the view tilts to where it starts, until the player tilts it
  bool sightDue_ = false;  // his implant's light waits for the crosshair's point
  bool inVisor_ = false;   // the visor took over from the mode
};

} // namespace c12
