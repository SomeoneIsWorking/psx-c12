// camera_motion.h — the main camera's source transform in a replay: the MATRIX its record points at (camera + 0x80,
// the camera's world rotation and position), which Camera_BuildMatrices turns into the view inside the draw section.
#pragma once

#include "replay/matrix_sample.h"

#include <optional>
#include <vector>

class Game;

namespace c12 {

class CameraMotion final : public psx::present::MotionSource {
public:
  // The cut declarations, outside a replay: Camera_Snap and Camera_PlaceAround.
  static void registerOverrides(Game &game);

  [[nodiscard]] const char *name() const override {
    return "camera";
  }
  void sample(Core &core) override;
  psx::present::MotionCount write(psx::present::GuestRedraw &redraw, float t) const override;

private:
  static void snapOverride(Core *core);
  static void placeAroundOverride(Core *core);
  // The main camera's source is `controller`'s rig transform from the next sample: it pairs with nothing.
  static void cut(Core &core, std::uint32_t controller);

  // The rig transforms cut since the last sample: the next sample of one pairs with nothing.
  std::vector<std::uint32_t> snapped_;
  std::optional<MatrixSample> from_;
  std::optional<MatrixSample> to_;
};

} // namespace c12
