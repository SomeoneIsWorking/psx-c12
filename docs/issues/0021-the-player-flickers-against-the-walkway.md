---
id: 0021
title: The player and his shadow flicker against the walkway
status: open
state_items: [S009]
tags: [rendering, flicker, user-report]
updated: 2026-12-22
created: 2026-12-22
---

# The player and his shadow flicker against the walkway

Player report `20261220-205332` (build 4161b69 on psxport 97e0fce8; 16:9, 60 fps, steady vertices and smooth geometry on). On the walkway the player's feet, his shadow and the railing change which is in
front from frame to frame. The marks are his feet, on the picture and on the last second of presents.

From the report's state, with no input, the whole picture (world and player) moves by about a pixel in a cycle of three
frames, 24 presents long without a change (2026-12-22, with the depth test of issue 0018 in). So the camera itself shakes.
Not known yet: whether a port feature (right-stick camera, draw distance, widescreen) causes it or retail does it too.

No port feature causes it: the same three-frame cycle shows with the right-stick camera off, at draw distance 0, with
widescreen off, with steady vertices and smooth geometry off, and with all of them off. Still open: whether retail shakes
the same way or something in the framework feeds it.
