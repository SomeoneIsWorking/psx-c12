#include "shooter/near_fade.h"

#include "core.h"
#include "depth_test.h"
#include "facts/title_facts.h"

#include <algorithm>
#include <cmath>

namespace c12 {
namespace {

using lucent::rotation::Vector3;

// In eye heights, the taller of Vaughan's and its own: gone at `from`, whole at `to`.
struct Range {
  double from;
  double to;
};
constexpr Range kHimself{.from = 0.4, .to = 0.75}; // from the camera to his head
constexpr Range kOthers{.from = 0.55, .to = 1.0};  // from the camera to the line they stand on
constexpr double kOverHead = 0.4;
constexpr int kMostObjects = 512;

double shareAt(double distance, const Range &range, double unit) {
  return std::clamp((distance / unit - range.from) / (range.to - range.from), 0.0, 1.0);
}

} // namespace

void NearFade::fade(Core &core, std::uint32_t object, double share) {
  const std::uint32_t slot = object != 0u ? core.mem_r32(object + kObjectSkeleton) : 0u;
  if (const std::uint32_t skeleton = slot != 0u ? core.mem_r32(slot) : 0u; skeleton != 0u) {
    skeletons_.push_back(skeleton);
    core.depthTest.fadeModel(skeleton, static_cast<float>(share));
  }
}

void NearFade::update(Core &core, std::uint32_t player, const Vector3 &eye, const Vector3 &pivot, double eyeHeight) {
  clear(core);
  std::uint32_t object = core.mem_r32(kObjectListHead);
  for (int left = kMostObjects; left > 0 && object != 0u && object != kObjectListSentinel; --left) {
    double share = 1.0;
    if (object == player) {
      share = shareAt(std::hypot(eye[0] - pivot[0], eye[1] - pivot[1], eye[2] - pivot[2]), kHimself, eyeHeight);
    } else if (core.mem_r32(object + kObjectActor) != 0u) {
      const std::uint32_t place = object + kObjectTransform + kMatrixTranslation;
      const auto word = [&core, place](std::uint32_t axis) {
        return static_cast<double>(static_cast<std::int32_t>(core.mem_r32(place + 4u * axis)));
      };
      const double height = core.mem_r16s(core.mem_r32(object + kObjectClass) + kClassEyeHeight);
      const double over = std::max({0.0, word(1) - height - eye[1], eye[1] - word(1)});
      if (over < kOverHead * eyeHeight) {
        share = shareAt(std::hypot(eye[0] - word(0), eye[2] - word(2), over), kOthers, std::max(eyeHeight, height));
      }
    }
    if (share < 1.0) {
      fade(core, object, share);
      fade(core, core.mem_r32(object + kObjectHeld), share);
    }
    object = core.mem_r32(object + kObjectNext);
  }
}

void NearFade::clear(Core &core) {
  if (!skeletons_.empty()) {
    skeletons_.clear();
    core.depthTest.showModels();
  }
}

bool NearFade::fades(std::uint32_t skeleton) const {
  return std::ranges::find(skeletons_, skeleton) != skeletons_.end();
}

} // namespace c12
