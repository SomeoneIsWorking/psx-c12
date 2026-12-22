// save_file.h — one C-12 save file's bytes (c12-decomp docs/saving.md): whether it is whole, where it was made, and the
// guest state it restores.
#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <vector>

class Core;

namespace c12 {

// Both checksums hold, as the card load checks them (SaveFile_CheckHeader, SaveState_Check).
bool saveIntact(std::span<const std::uint8_t> file);

// The mission it restores.
std::uint32_t saveMission(std::span<const std::uint8_t> file);

// The place its title names, without the play time.
std::string savePlace(std::span<const std::uint8_t> file);

// Builds the save of the play as it stands into the open save context's file buffer and returns it.
std::vector<std::uint8_t> buildSave(Core &core);

// Puts the file's state where a card load puts it.
void restoreSaveState(Core &core, std::span<const std::uint8_t> file);

std::vector<std::uint8_t> readGuest(Core &core, std::uint32_t address, std::uint32_t count);

} // namespace c12
