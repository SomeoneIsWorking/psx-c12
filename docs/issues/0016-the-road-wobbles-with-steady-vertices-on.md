---
id: 0016
title: The road wobbles with steady vertices on
status: resolved
state_items: [S009]
tags: [rendering, user-report]
updated: 2026-12-23
created: 2026-12-22
---

# The road wobbles with steady vertices on

Player report `20261220-204510` (build 4161b69 on psxport 97e0fce8; 16:9, 60 fps, steady vertices and smooth geometry on). In the first street the road's texture slides and bends in the player's foreground
while the camera moves, with the setting that removes vertex wobble on. The mark is the road beside the player's feet.

**Cause.** Affine texturing, the console's own: each road quad is stretched flat, so a lane line bends at every quad edge and the
bends move with the camera. Steady vertices moves corners, not textures. psxport's Perspective Textures setting corrects it, but it
works only on triangles with a depth, and C-12's ground had none before the terrain got one (issue 0018, 7cc656d).

**Fixed by the setting, 2026-12-23.** With Perspective Textures on, from the report's state, the lane lines and the kerb stay
straight through a slow turn (first, middle and last of 24 presents); off, they bend and shift in the same presents. Floor tiles, window frames and
the mast of reports 204614, 205332 and 205207 come out straight too, and nothing else in those pictures changes. The setting is
on by default in C-12 (`applyPictureDefaults`); a saved or environment choice outranks it. Seen with the default and with a saved
off on the street, inside the station building, on its walkway and in the scenes that open missions 3 and 7: only the textures'
bends differ.
