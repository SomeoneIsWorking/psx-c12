---
id: 0005
title: Save points save by themselves
status: done
state_items: [S024]
tags: [save, user-request]
updated: 2026-12-22
created: 2026-12-22
---

# Save points save by themselves

Asked for 2026-12-22: touching a save point inside a level saves the game, as a PC game's checkpoint does, with the
autosave icon and no menu.

A terminal is an object (`SaveTerminal_Update` `0x8009A684`) with a 200-unit trigger. Retail opens the card screen when
the player presses the action button inside it; walking up does nothing. It never reaches `Mission_SavePrompt`.

- The first frame the trigger is offered to the player, `StageAutosave::touchTerminal` builds the save the screen would
  write (`Save_BuildImage`, with his position and the objects) and keeps it as the newest copy. The card is not touched.
- It saves once a visit: a terminal is armed again when the player has been 400 units away, so standing on it, crossing
  its edge, or loading a save made there does not push out the backups.
- The action button still opens the screen, so a save by hand stays where it was.
- `PSXPORT_C12_AUTOSAVE` off is retail.

Seen 2026-12-22 (station, hidden, card copy): the player leaves the terminal, turns and walks back in; one save is kept as he
enters, the Saving icon shows for about two seconds, he keeps walking under the pad, and standing there saves no more. A
fresh start with that copy opens on CONTINUE, which puts him where it was made ((-166, 98) from the terminal; the older save
had him at (-46, 69)). The card file is the same in all six runs. Not seen: the action button opening the card screen.

Seen again 2026-12-26 at mission 2's terminal at 60 fps (the terminal moved under the player): one save kept, the Saving icon shown.
