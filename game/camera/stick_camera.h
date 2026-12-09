// stick_camera.h — the host right stick orbits the follow camera through the game's own manual-orbit path.
#pragma once

#include <cstdint>

class Core;
class Game;

namespace c12 {

// Camera_ManualInput (0x80015BB0, once a tick per camera controller) turns the pad's analog right stick, or its
// digital camera buttons, into the manual pitch and yaw targets the camera follows without a rate limit. The port's
// pad is digital, so the guest never sees a stick. With the setting on and the stick past retail's own threshold,
// this runs the guest's tail of that function on the host stick's values; otherwise the guest's body runs unchanged.
// The follow logic, collision, aiming and the in-betweens' camera track are the guest's. Evidence in c12-decomp
// docs/re-frontier.md (camera.manual-input).
class StickCamera {
public:
  static void registerOverrides(Game &game);

private:
  static void manualInputOverride(Core *core);
};

} // namespace c12
