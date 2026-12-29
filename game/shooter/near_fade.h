// near_fade.h — characters the shooter's camera comes too near to thin out instead of filling the picture: Vaughan with
// his back to a wall, or whoever stands beside the camera.
#pragma once

#include <lucent/rotation.h>

#include <cstdint>
#include <vector>

class Core;

namespace c12 {

class NearFade {
public:
  // `eye` is the camera, `pivot` Vaughan's head, `eyeHeight` how high that is.
  void update(Core &core,
              std::uint32_t player,
              const lucent::rotation::Vector3 &eye,
              const lucent::rotation::Vector3 &pivot,
              double eyeHeight);
  void clear(Core &core);
  // Whether the model instance at `skeleton` is thinned.
  [[nodiscard]] bool fades(std::uint32_t skeleton) const;

private:
  void fade(Core &core, std::uint32_t object, double share);

  std::vector<std::uint32_t> skeletons_;
};

} // namespace c12
