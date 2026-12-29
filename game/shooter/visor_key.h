// visor_key.h — the visor's button in the shooter mode, where its own (R2) aims.
#pragma once

class Core;

namespace c12 {

// The guest raises the visor while R2's button record is down. In the mode that record is rewritten after each
// Pad_Scan from the visor action (a key, or the right stick's click): one press raises the visor, the next lowers it.
class VisorKey {
public:
  // After Pad_Scan with the mode on. Whether the player holds the aim button.
  bool takeAim(Core &core);
  void rest();

private:
  bool pressed(Core &core);

  bool keyDown_ = false;
  bool up_ = false;   // the visor is asked for
  bool worn_ = false; // and the guest has raised it since
  bool sent_ = false; // the record was down after the last scan
  int waited_ = 0;
};

} // namespace c12
