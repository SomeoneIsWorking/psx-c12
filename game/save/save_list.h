// save_list.h — a plain list of saves in place of the memory card screens.
//
// Retail's SaveScreen_Update asks for a card slot, a block and a confirmation, and names the card in every text. Here
// the same screen, opened and closed by the same guest calls, is one list, newest first: each save's place and time,
// autosaves marked. LOAD GAME lists the player's saves and the kept copies and loads the one picked; a save terminal
// lists NEW SAVE and the player's saves, and asks before one is saved over. The card file keeps its format.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

class Core;
class Game;

namespace c12 {

class SaveList {
public:
  static void registerOverrides(Game &game);

private:
  enum class Page : std::uint8_t { List, Overwrite, Notice };

  struct Entry {
    std::string place;
    std::vector<std::uint8_t> bytes;
    std::uint64_t writtenAt = 0; // Unix seconds, 0 where the file carries none
    int block = 0;               // on the card; 0 for a kept copy
    bool automatic = false;
    bool intact = true;
  };

  static void updateOverride(Core *core);
  void open(Core &core, std::uint32_t context);
  void update(Core &core);
  void updateList(Core &core);
  void updateOverwrite(Core &core);
  void updateNotice(Core &core);
  void load(Core &core, const Entry &entry);
  // Into `block` of the card, or a new file when it is 0.
  void save(Core &core, int block);
  void notice(std::string text, bool closes);
  void close(Core &core);
  std::size_t rows() const;
  // The entry under the cursor; none on NEW SAVE or an empty list.
  const Entry *picked() const;
  // Up or down this frame, repeating while held: -1, 0 or 1.
  int step(Core &core);

  std::uint32_t context_ = 0;
  bool loads_ = false;
  Page page_ = Page::List;
  std::vector<Entry> entries_;
  std::size_t cursor_ = 0;
  std::size_t top_ = 0;
  int repeatIn_ = 0;
  bool overwrite_ = false;
  std::string notice_;
  bool noticeCloses_ = false;
  int noticeFrames_ = 0;
};

} // namespace c12
