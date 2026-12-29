// camera_motion.h — the main camera's source transform in a replay: the MATRIX its record points at (camera + 0x80,
// the camera's world rotation and position), which Camera_BuildMatrices turns into the view inside the draw section.
// The camera turns about its look-at: between two ticks the look-at keeps its place in the view, or moves evenly there.
#pragma once

#include "gte_registers.h"
#include "replay/matrix_sample.h"

#include <lucent/rotation.h>

#include <optional>
#include <vector>

class Game;

namespace c12 {

class CameraMotion final : public psx::present::MotionSource {
public:
  // The cut declarations, outside a replay: Camera_Snap and Camera_PlaceAround.
  static void registerOverrides(Game &game);
  // The main camera is somewhere else from the next sample on.
  static void cutView(Core &core);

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
  struct View {
    MatrixSample source;
    // The controller that placed the camera, and the point it looks at.
    std::uint32_t controller = 0;
    lucent::rotation::Vector3 lookAt{};
  };
  // Where the camera is under the rotation `shown`, `t` of the way from `from` to `to`.
  static psx::gte::TranslationWords
  position(const View &from, const View &to, const psx::gte::RotationWords &shown, float t);

  std::optional<View> from_;
  std::optional<View> to_;
};

} // namespace c12
