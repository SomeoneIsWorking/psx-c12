---
id: 0023
title: The frame rate drops at the keycard console
status: resolved
state_items: [S011]
tags: [performance, user-report]
updated: 2026-12-25
created: 2026-12-22
---

# The frame rate drops at the keycard console

Player report `20261220-205555` (build 4161b69 on psxport 97e0fce8; 16:9, 60 fps, steady vertices and smooth geometry on). The game slows down in the room with the keycard console.

## Cause and fix

psxport's: the reported build dropped in-betweens while a finished picture only waited for the display (psxport 9315a0b3, plan 0278, fixed
2026-12-24), so the room could fall to 30 pictures. Run about in the room from the report's state with that fix: every in-between is
shown. The room itself is cheap (48 M instructions a logic frame over all threads).
