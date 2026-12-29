#include "shooter/guest_trace.h"

#include "core.h"
#include "facts/title_facts.h"
#include "guest_call.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace c12 {
namespace {

using lucent::rotation::Vector3;

constexpr const char *kOwner = "C-12 shooter trace";
constexpr std::uint32_t kStackPointer = 29;
constexpr std::uint32_t kFrom = 0x0;
constexpr std::uint32_t kTo = 0x8;
constexpr std::uint32_t kHit = 0x10;

void writePoint(Core &core, std::uint32_t address, const Vector3 &point) {
  for (std::uint32_t axis = 0; axis < point.size(); ++axis) {
    const double whole = std::clamp(std::round(point[axis]), -32768.0, 32767.0);
    core.mem_w16(address + 2u * axis, static_cast<std::uint16_t>(static_cast<std::int16_t>(whole)));
  }
}

std::optional<TraceHit> trace(Core &core,
                              std::uint32_t function,
                              const Vector3 &from,
                              const Vector3 &to,
                              const std::array<std::uint32_t, 4> &middle) {
  GuestCalls calls(core, kHit + kTraceHitBytes);
  const std::uint32_t scratch = calls.scratch();
  writePoint(core, scratch + kFrom, from);
  writePoint(core, scratch + kTo, to);
  for (std::uint32_t word = 0; word < kTraceHitBytes; word += 4u) {
    core.mem_w32(scratch + kHit + word, 0u);
  }
  calls.stackArgument(4, middle[2]);
  calls.stackArgument(5, middle[3]);
  calls.stackArgument(6, scratch + kHit);
  if (psx::cpu::callGuestNowResult(core, kOwner, function, scratch + kFrom, scratch + kTo, middle[0], middle[1]) ==
      0u) {
    return std::nullopt;
  }
  TraceHit hit{.object = core.mem_r32(scratch + kHit + kTraceHitObject)};
  for (std::uint32_t axis = 0; axis < hit.point.size(); ++axis) {
    hit.point[axis] = core.mem_r16s(scratch + kHit + 2u * axis);
  }
  return hit;
}

} // namespace

GuestCalls::GuestCalls(Core &core, std::uint32_t scratch) : core_(core) {
  std::copy_n(core.r, 32, saved_);
  core.r[kStackPointer] -= kScratch + ((scratch + 7u) & ~7u);
}

GuestCalls::~GuestCalls() {
  std::copy_n(saved_, 32, core_.r);
}

std::uint32_t GuestCalls::scratch() const {
  return core_.r[kStackPointer] + kScratch;
}

void GuestCalls::stackArgument(std::uint32_t index, std::uint32_t value) {
  core_.mem_w32(core_.r[kStackPointer] + 4u * index, value);
}

std::optional<TraceHit> traceWorld(Core &core,
                                   const Vector3 &from,
                                   const Vector3 &to,
                                   std::uint32_t reject,
                                   std::uint32_t require,
                                   bool objects,
                                   std::uint32_t ignored) {
  return trace(core, kWorldTraceAddress, from, to, {reject, require, objects ? 1u : 0u, ignored});
}

std::optional<TraceHit> traceObjects(Core &core, const Vector3 &from, const Vector3 &to, std::uint32_t ignored) {
  return trace(core, kObjectTraceAddress, from, to, {kShotObjectFlags, 0u, 0u, ignored});
}

} // namespace c12
