#include "save/save_list.h"

#include "facts/title_facts.h"
#include "runtime/session.h"
#include "save/save_file.h"
#include "title/enhancements.h"

#include "core.h"
#include "game.h"
#include "guest_call.h"
#include "native_dispatch.h"

#include <lucent/log.h>

#include <algorithm>
#include <array>
#include <cstring>
#include <ctime>
#include <optional>
#include <string_view>
#include <utility>

namespace c12 {
namespace {

constexpr const char *kOwner = "c12::SaveList";
// Card files are the product code and a four-digit number, one block each.
constexpr std::string_view kFilePrefix = "BASCUS-94666";
constexpr std::uint32_t kDirectoryName = 0xAu;

// The list's place on the 512 x 240 screen, retail's row height.
constexpr int kCentre = 256;
constexpr int kTitleRow = 0x28;
constexpr int kFirstRow = 0x35;
constexpr int kRowHeight = 10;
constexpr std::size_t kVisibleRows = 15;
constexpr int kMessageRow = 0x76;
constexpr int kPlaceColumn = 90;
constexpr int kTimeColumn = 290;
constexpr int kMarkColumn = 400;
constexpr std::size_t kTextMax = 0x3F;

// Retail's text colours, with its font's code byte: a title, a row, a row that cannot be picked, the row picked.
constexpr std::uint32_t kTitleColour = 0xFFFFFFu;
constexpr std::uint32_t kRowColour = 0x2208020u;
constexpr std::uint32_t kDimColour = 0x2204020u;
constexpr std::uint32_t kPickedColour = 0x240FF40u;

// A held direction steps again after these frames, then each kRepeat.
constexpr int kRepeatFirst = 10;
constexpr int kRepeat = 3;
constexpr int kNoticeFrames = 40;

// The screen draws and plays from inside the guest's own call of SaveScreen_Update: a frame of stack holds the style
// record, text and fifth argument, and the registers come back as they were.
class GuestFrame {
public:
  static constexpr std::uint32_t kArguments = 0x10;
  static constexpr std::uint32_t kStyle = 0x20;
  static constexpr std::uint32_t kText = 0x38;
  static constexpr std::uint32_t kBytes = 0x80;

  explicit GuestFrame(Core &core) : core_(core), saved_(*static_cast<R3000 *>(&core)) {
    core.r[29] = saved_.r[29] - kBytes;
  }
  ~GuestFrame() {
    *static_cast<R3000 *>(&core_) = saved_;
  }
  GuestFrame(const GuestFrame &) = delete;
  GuestFrame &operator=(const GuestFrame &) = delete;

  std::uint32_t at(std::uint32_t offset) const {
    return core_.r[29] + offset;
  }

private:
  Core &core_;
  R3000 saved_;
};

void sound(Core &core, std::uint32_t address) {
  const GuestFrame frame(core);
  core.mem_w32(frame.at(GuestFrame::kArguments), 0u);
  psx::cpu::callGuestNow(core, kOwner, kSoundPlayAddress, address, 0u, 0u, 0u);
}

struct TextPlace {
  std::optional<int> x; // centred when there is none
  int y = 0;
};

void print(Core &core, std::string_view text, TextPlace place, std::uint32_t colour) {
  const GuestFrame frame(core);
  const std::string_view shown = text.substr(0, kTextMax);
  const std::uint32_t string = frame.at(GuestFrame::kText);
  for (std::uint32_t i = 0; i < shown.size(); ++i) {
    core.mem_w8(string + i, static_cast<std::uint8_t>(shown[i]));
  }
  core.mem_w8(string + static_cast<std::uint32_t>(shown.size()), 0u);
  if (!place.x) {
    const std::uint32_t width =
        psx::cpu::callGuestNowResult(core, kOwner, kTextWidthAddress, string, core.mem_r32(kMenuFontAddress + 4u), 0u);
    place.x = kCentre - static_cast<int>(width / 2u);
  }
  const std::uint32_t style = frame.at(GuestFrame::kStyle);
  core.mem_w32(style, kMenuFontAddress);
  core.mem_w32(style + 4u, colour);
  core.mem_w16(style + 8u, static_cast<std::uint16_t>(*place.x));
  core.mem_w16(style + 10u, static_cast<std::uint16_t>(place.y));
  core.mem_w16(style + 12u, 1u);
  core.mem_w32(style + 16u, core.mem_r32(kCameraPointerAddress));
  psx::cpu::callGuestNow(core, kOwner, kTextDrawAddress, style, string);
}

// One of the screen's own button prompts.
void prompt(Core &core, std::uint32_t place, std::uint32_t text) {
  const GuestFrame frame(core);
  for (std::uint32_t i = 0; i < 3; ++i) {
    core.mem_w32(frame.at(GuestFrame::kArguments + i * 4u), 0u);
  }
  psx::cpu::callGuestNow(core, kOwner, kPromptDrawAddress, place, text, 0u, core.mem_r32(kCameraPointerAddress));
}

// Retail darkens the play behind a save with one half-transparent tile at the front of the camera's table.
void dimPlay(Core &core) {
  constexpr std::uint32_t kTileBytes = 0x14u;
  const std::uint32_t packet = core.mem_r32(kPacketCursorAddress);
  if (packet + kTileBytes >= core.mem_r32(kPacketEndAddress)) {
    return;
  }
  core.mem_w32(kPacketCursorAddress, packet + kTileBytes);
  const std::uint32_t table = core.mem_r32(core.mem_r32(kCameraPointerAddress) + kCameraBuildTable);
  const std::uint32_t head = core.mem_r32(table);
  core.mem_w32(packet, 0x04000000u | (head & 0xFFFFFFu));
  core.mem_w32(packet + 4u, 0xE1000240u);
  core.mem_w32(packet + 8u, 0x62202020u);
  core.mem_w32(packet + 12u, 0u);
  core.mem_w32(packet + 16u, 0x00F00200u);
  core.mem_w32(table, (head & 0xFF000000u) | (packet & 0xFFFFFFu));
}

std::string timeText(std::uint64_t seconds) {
  if (seconds == 0u) {
    return {};
  }
  const auto time = static_cast<std::time_t>(seconds);
  const std::tm *local = std::localtime(&time);
  std::array<char, 32> text{};
  if (local == nullptr || std::strftime(text.data(), text.size(), "%d %b %H:%M", local) == 0) {
    return {};
  }
  return text.data();
}

std::string fileName(int number) {
  std::string digits = std::to_string(number);
  digits.insert(0, 4u - std::min<std::size_t>(digits.size(), 4u), '0');
  return std::string(kFilePrefix) + digits;
}

} // namespace

void SaveList::registerOverrides(Game &game) {
  psx::cpu::installNativeOverride(game.core, kSaveScreenUpdateAddress, "c12::SaveList", updateOverride);
}

void SaveList::updateOverride(Core *host) {
  Core &core = *host;
  if (!autosaveOn()) {
    psx::cpu::callOriginalOrPropagate(core, kSaveScreenUpdateAddress);
    return;
  }
  const std::uint32_t link = core.r[31];
  saveList(core).update(core);
  core.r[31] = link;
}

void SaveList::open(Core &core, std::uint32_t context) {
  context_ = context;
  loads_ = (core.mem_r32(context) & kSaveContextLoads) != 0u;
  page_ = Page::List;
  cursor_ = 0;
  top_ = 0;
  entries_.clear();
  // Save_BuildImage allocates a buffer whose word is 0, and the context comes from the heap as it was.
  for (std::uint32_t offset = kSaveContextFileBuffer; offset < kSaveContextBuffers; offset += 4u) {
    core.mem_w32(context + offset, 0u);
  }

  Memcard &card = core.game->memcard;
  card.init();
  for (std::uint32_t block = 1; block < Memcard::kBlocks; ++block) {
    std::array<std::uint8_t, Memcard::kFrameSize> directory{};
    if (!card.readFrame(block, directory.data()) || directory[0] != Memcard::kDirUsedFirst ||
        std::memcmp(directory.data() + kDirectoryName, kFilePrefix.data(), kFilePrefix.size()) != 0) {
      continue;
    }
    Entry entry;
    entry.block = static_cast<int>(block);
    entry.writtenAt = card.writtenAt(entry.block).value_or(0u);
    entry.bytes.resize(kSaveFileBytes);
    entry.intact = card.readFile(entry.block, 0u, entry.bytes) && saveIntact(entry.bytes);
    entry.place = entry.intact ? savePlace(entry.bytes) : "Damaged save";
    entries_.push_back(std::move(entry));
  }
  if (loads_) {
    for (auto &kept : core.game->cardAutosave.keptSaves()) {
      kept.bytes.resize(std::min<std::size_t>(kept.bytes.size(), kSaveFileBytes));
      // A save by hand is kept as a copy too.
      const bool onCard = std::ranges::any_of(entries_, [&](const Entry &entry) {
        return entry.bytes == kept.bytes;
      });
      if (onCard || !saveIntact(kept.bytes)) {
        continue;
      }
      std::string place = savePlace(kept.bytes);
      entries_.push_back({.place = std::move(place),
                          .bytes = std::move(kept.bytes),
                          .writtenAt = kept.writtenAt,
                          .block = 0,
                          .automatic = kept.automatic,
                          .intact = true});
    }
  }
  std::ranges::stable_sort(entries_, std::ranges::greater{}, &Entry::writtenAt);
  lucent::info("c12-saves", "{} list opened with {} saves", loads_ ? "load" : "save", entries_.size());
}

std::size_t SaveList::rows() const {
  return entries_.size() + (loads_ ? 0u : 1u);
}

const SaveList::Entry *SaveList::picked() const {
  const std::size_t first = loads_ ? 0u : 1u;
  return cursor_ >= first && cursor_ - first < entries_.size() ? &entries_[cursor_ - first] : nullptr;
}

int SaveList::step(Core &core) {
  const std::uint32_t pressed = core.mem_r32(kPressedButtonsAddress) & (kPressedUp | kPressedDown);
  const std::uint32_t held = core.mem_r32(kHeldButtonsAddress) & (kPressedUp | kPressedDown);
  if (pressed != 0u) {
    repeatIn_ = kRepeatFirst;
  } else if (held == 0u || --repeatIn_ > 0) {
    return 0;
  } else {
    repeatIn_ = kRepeat;
  }
  const std::uint32_t now = pressed != 0u ? pressed : held;
  sound(core, kMenuMoveSoundAddress);
  return (now & kPressedUp) != 0u ? -1 : 1;
}

void SaveList::update(Core &core) {
  const std::uint32_t context = core.mem_r32(kSaveContextAddress);
  // The play stands still behind the screen; SaveScreen_Close lets it go.
  const std::uint32_t flags = core.mem_r32(kScreenFlagsAddress);
  const bool opened = (flags & kScreenHoldsPlay) == 0u;
  if (opened) {
    core.mem_w32(kScreenFlagsAddress, flags | kScreenHoldsPlay);
    core.mem_w32(kPlayHeldAddress, 1u);
  }
  if (opened || context != context_) {
    // The press that opened the screen is not one for the list.
    open(core, context);
    return;
  }
  if (!loads_) {
    dimPlay(core);
  }
  switch (page_) {
  case Page::List:
    updateList(core);
    break;
  case Page::Overwrite:
    updateOverwrite(core);
    break;
  case Page::Notice:
    updateNotice(core);
    break;
  }
}

void SaveList::updateList(Core &core) {
  print(core, loads_ ? "Load game" : "Save game", {std::nullopt, kTitleRow}, kTitleColour);
  const std::size_t count = rows();
  if (count == 0) {
    print(core, "No saved games", {std::nullopt, kMessageRow}, kRowColour);
  } else if (const int moved = step(core); moved != 0) {
    cursor_ = (cursor_ + count + static_cast<std::size_t>(moved + static_cast<int>(count))) % count;
  }
  top_ = std::clamp(top_, cursor_ + 1u > kVisibleRows ? cursor_ + 1u - kVisibleRows : 0u, cursor_);
  for (std::size_t row = top_; row < std::min(count, top_ + kVisibleRows); ++row) {
    const int y = kFirstRow + static_cast<int>(row - top_) * kRowHeight;
    const std::uint32_t colour = row == cursor_ ? kPickedColour : kRowColour;
    if (!loads_ && row == 0) {
      print(core, "New save", {kPlaceColumn, y}, colour);
      continue;
    }
    const Entry &entry = entries_[row - (loads_ ? 0u : 1u)];
    print(core, entry.place, {kPlaceColumn, y}, entry.intact || row == cursor_ ? colour : kDimColour);
    if (const std::string time = timeText(entry.writtenAt); !time.empty()) {
      print(core, time, {kTimeColumn, y}, colour);
    }
    if (entry.automatic) {
      print(core, "Autosave", {kMarkColumn, y}, colour);
    }
  }
  prompt(core, kPromptBackAddress, kBackText);
  if (count != 0) {
    prompt(core, kPromptAcceptAddress, kSelectText);
  }
  const std::uint32_t pressed = core.mem_r32(kPressedButtonsAddress);
  if ((pressed & kPressedBack) != 0u) {
    sound(core, kMenuAcceptSoundAddress);
    core.mem_w32(kScreenResultAddress, core.mem_r32(kScreenResultAddress) | kScreenLeft);
    close(core);
    return;
  }
  if ((pressed & kPressedAccept) == 0u || count == 0) {
    return;
  }
  sound(core, kMenuAcceptSoundAddress);
  const Entry *entry = picked();
  if (entry == nullptr) {
    save(core, 0);
  } else if (!loads_) {
    overwrite_ = false;
    page_ = Page::Overwrite;
  } else if (entry->intact) {
    load(core, *entry);
  } else {
    notice("This save is damaged and cannot be loaded", false);
  }
}

void SaveList::updateOverwrite(Core &core) {
  const Entry *entry = picked();
  if (entry == nullptr) {
    page_ = Page::List;
    return;
  }
  if (step(core) != 0) {
    overwrite_ = !overwrite_;
  }
  print(core, "Overwrite this save?", {std::nullopt, kMessageRow}, kTitleColour);
  print(core, entry->place + "  " + timeText(entry->writtenAt), {std::nullopt, kMessageRow + kRowHeight}, kRowColour);
  print(core, "Yes", {std::nullopt, kMessageRow + 2 * kRowHeight}, overwrite_ ? kPickedColour : kRowColour);
  print(core, "No", {std::nullopt, kMessageRow + 3 * kRowHeight}, overwrite_ ? kRowColour : kPickedColour);
  prompt(core, kPromptBackAddress, kBackText);
  prompt(core, kPromptAcceptAddress, kSelectText);
  const std::uint32_t pressed = core.mem_r32(kPressedButtonsAddress);
  if ((pressed & (kPressedAccept | kPressedBack)) == 0u) {
    return;
  }
  sound(core, kMenuAcceptSoundAddress);
  page_ = Page::List;
  if ((pressed & kPressedAccept) != 0u && overwrite_) {
    save(core, entry->block);
  }
}

void SaveList::updateNotice(Core &core) {
  print(core, notice_, {std::nullopt, kMessageRow}, kTitleColour);
  const bool pressed = (core.mem_r32(kPressedButtonsAddress) & (kPressedAccept | kPressedBack)) != 0u;
  if (!noticeCloses_) {
    prompt(core, kPromptBackAddress, kBackText);
    if (pressed) {
      sound(core, kMenuAcceptSoundAddress);
      page_ = Page::List;
    }
    return;
  }
  if (pressed || --noticeFrames_ <= 0) {
    close(core);
  }
}

void SaveList::notice(std::string text, bool closes) {
  notice_ = std::move(text);
  noticeCloses_ = closes;
  noticeFrames_ = kNoticeFrames;
  page_ = Page::Notice;
}

// The state goes where the card load puts it; SaveScreen_Close then leaves the front end as that load does.
void SaveList::load(Core &core, const Entry &entry) {
  restoreSaveState(core, entry.bytes);
  lucent::info("c12-saves", "loading \"{}\", mission {}", entry.place, saveMission(entry.bytes));
  core.mem_w32(context_, core.mem_r32(context_) | kSaveContextLoaded);
  close(core);
}

void SaveList::save(Core &core, int block) {
  std::vector<std::uint8_t> file = buildSave(core);
  const std::vector<std::uint8_t> kept = file;
  file.resize(Memcard::kBlockBytes);
  Memcard &card = core.game->memcard;
  if (block == 0) {
    int number = 0;
    while (card.dirFind(fileName(number).c_str()) > 0) {
      ++number;
    }
    block = card.dirCreate(fileName(number).c_str(), Memcard::kBlockBytes);
    if (block <= 0) {
      notice("No room for a new save. Pick one to save over", false);
      return;
    }
  }
  if (!card.writeFile(block, 0u, file)) {
    lucent::error("c12-saves", "block {} was not written", block);
    notice("The game could not be saved", false);
    return;
  }
  card.stampWritten(block);
  core.game->cardAutosave.keptBytes(std::string(kFilePrefix).c_str(), kept, false);
  lucent::info("c12-saves", "saved \"{}\" in block {}", savePlace(kept), block);
  notice("Game saved", true);
}

void SaveList::close(Core &core) {
  psx::cpu::callGuestNow(core, kOwner, kSaveScreenCloseAddress);
  context_ = 0;
  entries_.clear();
}

} // namespace c12
