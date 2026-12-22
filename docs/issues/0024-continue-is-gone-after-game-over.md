---
id: 0024
title: CONTINUE is gone from the title menu after a game over
status: resolved
state_items: [S024]
tags: [save, front-end, user-report]
updated: 2026-12-22
created: 2026-12-22
---

# CONTINUE is gone from the title menu after a game over

Player report `20261220-205741` (build 4161b69 on psxport 97e0fce8; 16:9, 60 fps, steady vertices and smooth geometry on). After GAME OVER the title menu opens on LOAD GAME, NEW GAME and OPTIONS, with no
CONTINUE, though the newest autosave copy is there and the same session's first menu led with it.

Seen 2026-12-22: from the report's state, with a kept save in place, the menu after the game over shows CONTINUE, selected,
above LOAD GAME.

## Cause and fix

The label's text slot is 0 at boot, but points at the game's empty string once a mission's texts were unloaded; the port took
that for a slot in use. `TextSlot` accepts an empty string and puts back what it found.
