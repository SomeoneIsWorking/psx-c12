---
id: 0010
title: One options menu in the game's own look
status: done
state_items: [S014]
tags: [front-end, menu]
created: 2026-12-24
updated: 2026-12-24
---

# One options menu in the game's own look

The user, 2026-12-24: the plain grey menu does not ship; each game gets a menu of its own (psxport plan 0281).

- The port's menu takes the look of the game's pause menu (`assets/menu`): dark green glass in a thin green frame, a blue strip
  for the title, techno capitals (Aldrich, OFL), a frame around the chosen row.
- OPTIONS opens it on the title's menu, and in the pause menu, where one Options row stands for CONTROLLER, SOUND and SCREEN SETUP
  (`OptionsMenu`). Esc opens it anywhere. The pause menu is not drawn behind it.
- The game's own options are rows of it, kept in the settings file and given to the game whatever a save holds (`game_options`):
  music, speech, effects, speakers, brightness.
- Left out: VIBRATION (the port drives no motor yet) and the picture's position on a television.
- The pause menu's two hints that name the d-pad and the Start button are hidden.
- The two rows plan 0004 added to the game's OPTIONS are gone with that screen.

Seen 2026-12-24 at 1920x1080: OPTIONS from the title and the pause menu with keyboard and controller, every page, and back to the same
screen; music, speakers and brightness changed reach the game's own values, and the street gets brighter.

Draw distance was a percentage nobody could read (user, 2026-12-24): it is now Vanilla, Far and Farthest.

A Saves page holds quick save, quick load, its undo and the backups (psxport 0288, 2026-12-24). The game stands still behind the menu when
Esc opens it in play.

The touch screen had too many buttons, and crouch did not read as crouch (user, 2026-12-24). Now Fire does Use as well, Next Weapon comes up
with a second weapon, Lock On is off until it is added, and the health gauge keeps its corner. Seen at 2400x1080 on the Ally.
