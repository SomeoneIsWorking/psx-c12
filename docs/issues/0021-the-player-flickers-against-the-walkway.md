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

## Cause

Two things. In the report's last second of presents (`motion.png`) a post of the railing kinks at its middle and back, and the
shadow bites into the rail in front of it, from one present to the next. With the depth test of issue 0018 and the current
psxport neither happens: over 12 consecutive presents the post is straight and the rail stays in front.

What is left is the game's own: standing on the walkway the player's height goes 317, 315, 316 and round again (`0x800F12A4`; he
sinks a unit a tick until the floor puts him back two units up), and the camera follows, so the whole picture moves by about a
pixel of the original in a cycle of three ticks. No port setting changes it. Open until that settles.
