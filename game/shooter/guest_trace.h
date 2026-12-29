// guest_trace.h — the game's own rays through the world and its objects, from native code.
#pragma once

#include <lucent/rotation.h>

#include <cstdint>
#include <optional>

class Core;

namespace c12 {

struct TraceHit {
  lucent::rotation::Vector3 point{};
  std::uint32_t object = 0; // 0 for the world
};

// The guest's registers and stack pointer as they were, after calls made from inside one of its functions; `scratch`
// bytes of its stack are free meanwhile, above the calls' own stack arguments.
class GuestCalls {
public:
  static constexpr std::uint32_t kStackArguments = 0x10; // the fifth argument on
  static constexpr std::uint32_t kScratch = 0x20;

  explicit GuestCalls(Core &core, std::uint32_t scratch = 0);
  ~GuestCalls();
  GuestCalls(const GuestCalls &) = delete;
  GuestCalls &operator=(const GuestCalls &) = delete;

  [[nodiscard]] std::uint32_t scratch() const;
  void stackArgument(std::uint32_t index, std::uint32_t value); // 4 on

private:
  Core &core_;
  std::uint32_t saved_[32]{};
};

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
