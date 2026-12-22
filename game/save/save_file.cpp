#include "save/save_file.h"

#include "facts/title_facts.h"

#include "core.h"
#include "guest_call.h"

#include <algorithm>

namespace c12 {
namespace {

// The title: Shift-JIS from +4, the place in 22 full-width characters and then the play time.
constexpr std::size_t kTitle = 4;
constexpr std::size_t kPlaceCharacters = 22;

std::uint32_t byteSum(std::span<const std::uint8_t> bytes) {
  std::uint32_t sum = 0;
  for (const std::uint8_t byte : bytes) {
    sum += byte;
  }
  return sum;
}

std::uint32_t word(std::span<const std::uint8_t> bytes, std::uint32_t offset) {
  return bytes[offset] | (bytes[offset + 1] << 8) | (bytes[offset + 2] << 16) |
         (static_cast<std::uint32_t>(bytes[offset + 3]) << 24);
}

// The full-width letters, digits and marks the title's writer makes from ASCII; a space for anything else.
char narrow(std::uint32_t character) {
  if (character >= 0x824Fu && character <= 0x8258u) {
    return static_cast<char>('0' + (character - 0x824Fu));
  }
  if (character >= 0x8260u && character <= 0x8279u) {
    return static_cast<char>('A' + (character - 0x8260u));
  }
  if (character >= 0x8281u && character <= 0x829Au) {
    return static_cast<char>('a' + (character - 0x8281u));
  }
  switch (character) {
  case 0x8144u:
    return '.';
  case 0x8146u:
    return ':';
  case 0x8166u:
    return '\'';
  case 0x817Cu:
    return '-';
  default:
    return ' ';
  }
}

} // namespace

bool saveIntact(std::span<const std::uint8_t> file) {
  return file.size() >= kSaveHeaderBytes + kSaveStateBytes &&
         byteSum(file.first(kSaveHeaderSumBytes)) == word(file, kSaveHeaderSumBytes) &&
         byteSum(file.subspan(kSaveHeaderBytes + 4u, kSaveStateBytes - 4u)) == word(file, kSaveHeaderBytes);
}

std::uint32_t saveMission(std::span<const std::uint8_t> file) {
  return word(file, kSaveHeaderBytes + kSaveStateMission) & ~kSaveStateMissionStart;
}

std::string savePlace(std::span<const std::uint8_t> file) {
  std::string place;
  for (std::size_t i = 0; i < kPlaceCharacters; ++i) {
    const std::size_t at = kTitle + i * 2u;
    place.push_back(narrow(static_cast<std::uint32_t>(file[at]) << 8u | file[at + 1u]));
  }
  place.erase(place.find_last_not_of(' ') + 1u);
  return place;
}

std::vector<std::uint8_t> buildSave(Core &core) {
  psx::cpu::callGuestNow(core, "c12::buildSave", kSaveBuildImageAddress);
  return readGuest(core, core.mem_r32(core.mem_r32(kSaveContextAddress) + kSaveContextFileBuffer), kSaveFileBytes);
}

void restoreSaveState(Core &core, std::span<const std::uint8_t> file) {
  for (std::uint32_t i = 0; i < kSaveStateBytes; ++i) {
    core.mem_w8(kSaveStateAddress + i, file[kSaveHeaderBytes + i]);
  }
}

std::vector<std::uint8_t> readGuest(Core &core, std::uint32_t address, std::uint32_t count) {
  std::vector<std::uint8_t> bytes(count);
  for (std::uint32_t i = 0; i < count; ++i) {
    bytes[i] = core.mem_r8(address + i);
  }
  return bytes;
}

} // namespace c12
