---
id: 0006
title: A plain list of saves instead of the card screens
status: in-progress
state_items: [S024]
tags: [save, front-end, user-request]
updated: 2026-12-22
created: 2026-12-22
---

# A plain list of saves instead of the card screens

Asked for 2026-12-22 (psxport plan 0245): saving and loading should be like a PC game's, with no memory card business.

All of C-12's card text is drawn by one screen (`SaveScreen_Update` `0x80059BD0`, its text `0x8005B8AC`, its input
`0x8005C3FC`), opened by a terminal's action button (save), by the title menu's LOAD GAME (load) and by the chapter
prompt when the autosave is off:

| text | when | becomes |
|---|---|---|
| Accessing MEMORY CARD - please wait | each entry | not shown |
| Select MEMORY CARD, slot 1, slot 2 | each entry | not shown; the list opens |
| MEMORY CARD is not inserted | no card | not shown |
| MEMORY CARD is unformatted, Do you want to format, Formatting, Format failed | blank card | not shown |
| Select save block, Empty block, Used block, Corrupted C-12 block | the block list | the list of saves |
| No C-12 files found on MEMORY CARD | load, no save | NO SAVED GAMES |
| Confirm Load Game? | load | not shown; the pick loads |
| Overwrite block? | save over one | OVERWRITE THIS SAVE? |
| Confirm Save Game? | an empty block | not shown; NEW SAVE saves |
| Saving, Loading ... do not remove MEMORY CARD | card transfer | not shown |
| MEMORY CARD is full | save, no block | no room for a new save, with the list to save over |
| Save failed, Load failed | a real failure | kept |

The list is newest first, each row the place, the date and time it was made and AUTOSAVE where it is one. Saving leads
with NEW SAVE. It is drawn with the game's own font and sounds. The card file keeps its format.

The list is built and loads a save, but is not on main: it waits for `CardAutosave::keptSaves()` on psxport main (issue 0246
there). Until then LOAD GAME and a terminal show the card screens.
