---
id: 0022
title: Indoor wall pieces come and go
status: open
state_items: [S008]
tags: [rendering, culling, user-report]
updated: 2026-12-22
created: 2026-12-22
---

# Indoor wall pieces come and go

Player report `20261220-205527` (build 4161b69 on psxport 97e0fce8; 16:9, 60 fps, steady vertices and smooth geometry on). Indoors, pieces of the back wall and of the ledge in the foreground change from frame
to frame while the camera turns slowly. The marks cover the left third of the wall.

The report's last second of presents (`motion.png`) shows what goes: a whole door in the back wall, left of the player and
inside the 4:3 picture, disappears while the camera turns right, as the next room leaves the picture. An object is dropped, not
wall polygons.
