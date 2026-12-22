---
id: 0020
title: The junction box cannot be targeted at a larger draw distance
status: resolved
state_items: [S022]
tags: [gameplay, draw-distance, user-report]
updated: 2026-12-22
created: 2026-12-22
---

# The junction box cannot be targeted at a larger draw distance

Player reports `20261220-205207` (filed as draw distance 50; the settings in the report say 400) and `20261220-205250` (25, seconds later) (build 4161b69 on psxport 97e0fce8; 16:9, 60 fps, steady vertices and smooth geometry on). In the aiming
view the crosshair is on the junction box over the walkway. At 400 the visor reads NO INFORMATION and the box cannot be
shot; at 25 it reads JUNCTION BOX, health 100%, 17M, with the target brackets on it. The box has to be destroyed to go on.

## Cause and fix

`VisorAim_Update` (`0x800364A8`) reads the main camera's depth range as a signed half word to limit what can be aimed at.
A range stretched past 32767 reads as negative, so nothing is in reach. `RetailDepthRange` gives game logic the retail range.

Seen 2026-12-22 from both reports' states with the visor held: at 0, 25 and 400 the visor reads JUNCTION BOX, health 100%,
with the brackets on it.
