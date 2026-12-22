---
id: 0007
title: A minimap in play, from the game's own map
status: planned
state_items: [S025]
tags: [hud, user-request]
updated: 2026-12-22
created: 2026-12-22
---

# A minimap in play, from the game's own map

Asked for 2026-12-22: a minimap, as a nice-to-have. Recorded only; nothing starts until the user asks for it.

The game already has a full map, "Internal GPS", the last page of the SELECT inventory: green lines for the walls of the
player's floor, other colours for lines of kind 1, a red arrow for the player, moved and zoomed with the pad.
Nothing of it shows in play, and no radar was found. A minimap is that map in a corner, so nothing has to be cut out of the
level or collision geometry.

What the binary holds (`Mission_Load` and the inventory; read 2026-12-22):

- `gp+0x254` points at the mission's plan (magic `PLAN`) and stays there in play; it is 0 where the page reads "Internal
  GPS down - no signal". +0x08 the count of polylines, +0x10 the polylines (8 bytes: point count, first index, floor,
  kind), +0x14 the points (s16 x, z), +0x18 their u16 indices, +0x1C the zones (0x50 bytes), +0x20 the zones of each
  section (first, count). In the Railway station: 91 polylines on two floors.
- `0x800527A0` finds the zone a world position is in and turns it into plan coordinates and a floor, so a save terminal's
  position goes through the same call.
- `0x80052064` draws the page on a camera of its own (`gp+0x258`), only while that camera is shown.

Design:

- Native, in a corner clear of the health bar and the weapon, at the output's resolution: the lines of the player's floor
  in the page's green, his arrow in the middle, centred on his position. Hidden in cinemas, menus and the visor, and where
  the mission has no plan.
- Marks: save terminals first, then doors or exits and the current objective if the game holds a place for them. No enemies: the page shows none.
- Its position and heading go through the draw replay, so it moves at 60 fps.
- A row in the game's options. A key to show or hide it only if one is free; no pad button is, SELECT opens the map.
- One level shown as frames before any polish; the user judges the look.

Open: whether the map turns with the camera or stays north up as the page does; what kind 1 lines are.
