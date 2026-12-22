---
id: 0023
title: The frame rate drops at the keycard console
status: open
state_items: [S011]
tags: [performance, user-report]
updated: 2026-12-22
created: 2026-12-22
---

# The frame rate drops at the keycard console

Player report `20261220-205555` (build 4161b69 on psxport 97e0fce8; 16:9, 60 fps, steady vertices and smooth geometry on). The game slows down in the room with the keycard console.

Not reproduced (2026-12-22): from the report's state an unpaced run holds 30 logic frames a second; 52.4 M instructions a logic
frame over all threads (game logic 19.7, replay 14.5, render thread 11.4), 165 draws, 15 target syncs, 38 M pixels and 10.6 M
copied pixels a present at 2940x1846.
