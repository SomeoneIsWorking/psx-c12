---
id: 0006
title: A plain list of saves instead of the card screens
status: done
state_items: [S024]
tags: [save, front-end, user-request]
updated: 2026-12-23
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

`c12::SaveList` (`game/save/save_list.*`), while the autosave is on; with it off, retail's screens stay. LOAD GAME also lists the
kept copies (`CardAutosave::keptSaves()`), once each; a copy of a save since written over is marked AUTOSAVE too.

Seen 2026-12-23, hidden: LOAD GAME with a card save and two kept copies lists three rows, newest first, and the third loads its mission.
On the railway station's terminal, NEW SAVE writes a second file and play goes on; OVERWRITE THIS SAVE? opens on No, and Yes writes over
the picked save only; Back leaves. Cross opens the terminal while the player stands on it, seen
with nothing written to memory, with the autosave on (this list) and off (retail's card screens). While he crouches (Circle) Cross
does nothing there, with either: the game's own rule (c12-decomp `docs/saving.md`).

With all 15 blocks taken NEW SAVE says there is no room and returns to the list; a damaged save is dimmed, named so, and does not load.

Not seen yet: an empty list, a failed write.
