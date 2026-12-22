---
id: 0022
title: Indoor wall pieces come and go
status: resolved
state_items: [S008]
tags: [rendering, culling, user-report]
updated: 2026-12-23
created: 2026-12-22
---

# Indoor wall pieces come and go

Player report `20261220-205527` (build 4161b69 on psxport 97e0fce8; 16:9, 60 fps, steady vertices and smooth geometry on). Indoors, pieces of the back wall and of the ledge in the foreground change from frame
to frame while the camera turns slowly. The marks cover the left third of the wall.

The report's last second of presents (`motion.png`) shows what goes: a whole door in the back wall, left of the player and
inside the 4:3 picture, disappears while the camera turns right, as the next room leaves the picture. An object is dropped, not
wall polygons.

**Cause.** The wall there is solid: the door belongs to a room behind it. Whole polygons were sorted by one depth each, so the far
door drew over the nearer wall, and it went when its cell left the view. The same fault as issue 0018, fixed by its depth per
point (7cc656d).

**Seen 2026-12-23**, the camera turned over 18 steps from the report's state by one binary, with the depth marks left out and
with them in. Without: the door shows through the wall and pops in between two steps, and part of a car from another room shows over
the ledge on the right. With: the wall covers both at every step.
