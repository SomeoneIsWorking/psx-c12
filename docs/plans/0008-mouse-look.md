---
id: 0008
title: The mouse turns the camera and aims the visor
status: done
state_items: [S023]
tags: [input, user-request]
updated: 2026-12-23
created: 2026-12-23
---

# The mouse turns the camera and aims the visor

psxport plan 0241 asked for it in every title with a right-stick camera. psxport gives the motion of a pad frame, its
sensitivity and inversion, and three rows on the Mods tab (Mouse Look, Mouse Sensitivity, Invert Mouse Y).

- `StickCamera` adds the distance to the follow camera's manual targets, one 4096th of a turn a count, within the game's own
  pitch limits. Mouse right looks right and mouse up looks up. The right stick keeps the game's sense: its right carries the
  camera right round the player, so the view turns left. Scripted shots, which take no stick, take no mouse.
- `VisorAim` adds it to the visor's angles while the visor is worn; the crosshair stays in the middle.
- A pad replay carries no mouse.

Seen 2026-12-23, hidden, with injected motion: in the first street 100 counts right turn the view 99 to 100 units right and 100
left bring it back, 60 up raise it 60, eight single counts turn 8; the same in the visor. A real mouse in a shown window was not
tried.
