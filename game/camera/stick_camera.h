// stick_camera.h — the right-stick camera: retail's own analog orbit, turned the way the player set, and an R3
// recentre; and the mouse on the same orbit.
#pragma once

class Core;
class Game;

namespace c12 {

// With the setting on the pad answers as a DualShock in analog mode (Runtime::analogPad), so Pad_Scan fills
// g_PadRightStick and Camera_ManualInput (0x80015BB0, once a tick per camera controller) orbits the follow camera from
// it, and the left stick moves Vaughan through retail's own analog path. Around that function this adds what retail
// lacks: its orbit goes the way the stick pushes the eye, so both words are written for the call as the look the shared
// owner asks for (psxport input/camera_stick.h); and R3, which no retail action reads, asks the controller's own
// one-shot "behind the target" mode for the next tick. The mouse's distance is added to the same manual targets, with
// the right-stick setting on or off. Evidence in c12-decomp docs/re-frontier.md (camera.manual-input).
class StickCamera {
public:
  static void registerOverrides(Game &game);

private:
  static void manualInputOverride(Core *core);
};

} // namespace c12
