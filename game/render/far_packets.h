// far_packets.h — the terrain packets the guest's packet pool has no room for, kept on the host until the submit.
//
// Terrain is drawn nearest cell first and retail stops when the pool is full, so with an increased draw distance the
// farthest cells went missing. While the main camera draws into the long table, WorldMeshPass keeps such packets here
// by the table entry they belong to, and the splice into the camera's own table (camera_depth) hands them to
// HostPackets.

#pragma once

#include "projected_vertex.h"

#include <cstddef>
#include <cstdint>
#include <vector>

class Core;

namespace c12 {

class FarPackets {
public:
  // The pool a stored cell leaves free for what is drawn after the terrain.
  static constexpr std::uint32_t kPoolReserve = 0x8000;

  void clear();
  // Keeps the packet of `count` words after the tag at `packet`, which the table entry at `entry` would draw next.
  void keep(Core &core, std::uint32_t entry, std::uint32_t packet, std::size_t count);
  // The table is about to be walked: its entries follow highest first.
  void beginSplice();
  // Draws the packets of the entry at `entry` right after `node` in the walk from `root`.
  void place(Core &core, std::uint32_t entry, std::uint32_t root, std::uint32_t node);

private:
  struct Packet {
    std::uint32_t entry = 0;
    std::uint32_t site = 0;
    std::size_t first = 0;
    std::size_t count = 0;
  };
  std::vector<Packet> packets_;
  std::vector<std::uint32_t> words_;
  std::vector<psx::gte::WordPlace> places_;
};

} // namespace c12
