#include "render/far_packets.h"

#include "core.h"
#include "emit_memory.h"

#include <lucent/log.h>

#include <algorithm>
#include <span>

namespace c12 {

void FarPackets::clear() {
  packets_.clear();
  words_.clear();
  places_.clear();
}

void FarPackets::keep(Core &core, std::uint32_t entry, std::uint32_t packet, std::size_t count) {
  const std::size_t first = words_.size();
  words_.resize(first + count);
  places_.resize(first + count);
  const std::uint32_t start = packet + 4u;
  const std::span<std::uint32_t> words = std::span(words_).subspan(first);
  for (std::size_t i = 0; i < count; ++i) {
    words[i] = core.mem_r32(start + static_cast<std::uint32_t>(i) * 4u);
  }
  const std::uint32_t site =
      psx::present::EmitMemory(core).placeWords(start, words, words, std::span(places_).subspan(first));
  packets_.push_back({.entry = entry, .site = site, .first = first, .count = count});
}

void FarPackets::beginSplice() {
  if (packets_.empty()) {
    return;
  }
  lucent::debug("c12-draw", "{} terrain packets past the packet pool", packets_.size());
  // An entry draws what was linked last first; `place` takes them from the back.
  std::ranges::stable_sort(packets_, {}, &Packet::entry);
}

void FarPackets::place(Core &core, std::uint32_t entry, std::uint32_t root, std::uint32_t node) {
  while (!packets_.empty() && packets_.back().entry >= entry) {
    const Packet &packet = packets_.back();
    core.hostPackets.insertAfter(
        core,
        root,
        node,
        {.words = std::span<const std::uint32_t>(words_).subspan(packet.first, packet.count),
         .places = std::span<const psx::gte::WordPlace>(places_).subspan(packet.first, packet.count)},
        packet.site);
    packets_.pop_back();
  }
}

} // namespace c12
