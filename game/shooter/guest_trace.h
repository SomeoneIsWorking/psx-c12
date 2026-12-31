// guest_trace.h — the game's own rays through the world and its objects, from native code.
#pragma once

#include "guest_call.h"

#include <lucent/rotation.h>

#include <cstdint>
#include <optional>

class Core;

namespace c12 {

struct TraceHit {
  lucent::rotation::Vector3 point{};
  std::uint32_t object = 0; // 0 for the world
};

using psx::cpu::GuestCalls;

// The nearest world polygon with every attribute of `require` and none of `reject`, or, with `objects`, the nearest
// object if closer.
std::optional<TraceHit> traceWorld(Core &core,
                                   const lucent::rotation::Vector3 &from,
                                   const lucent::rotation::Vector3 &to,
                                   std::uint32_t reject,
                                   std::uint32_t require,
                                   bool objects,
                                   std::uint32_t ignored);
// The nearest object a shot hits.
std::optional<TraceHit> traceObjects(Core &core,
                                     const lucent::rotation::Vector3 &from,
                                     const lucent::rotation::Vector3 &to,
                                     std::uint32_t ignored);

} // namespace c12
