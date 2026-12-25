---
id: 0021
title: The player and his shadow flicker against the walkway
status: resolved
state_items: [S009]
tags: [rendering, flicker, user-report]
updated: 2026-12-25
created: 2026-12-22
---

# The player and his shadow flicker against the walkway

Player report `20261220-205332` (build 4161b69 on psxport 97e0fce8; 16:9, 60 fps, steady vertices and smooth geometry on). On the walkway the player's feet, his shadow and the railing change which is in
front from frame to frame. The marks are his feet, on the picture and on the last second of presents.

## Cause and fix

The walkway is an object. The game finds its floor with a vertical ray 12000 units long and places the hit in 4096ths of it, counted from
the player's own height: steps of three units. So the floor moved with him: he sank two units, was put back, and the camera and the whole
picture followed, for ever. `game/collision/floor_probe.*` computes the height from the box's face. Seen from the report's state: he and
the camera stand still, in-betweens included, and walk on along the walkway. (The railing in front of his feet was fixed with issue 0018.)
