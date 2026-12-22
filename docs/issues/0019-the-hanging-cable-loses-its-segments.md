---
id: 0019
title: The hanging cable loses its segments
status: resolved
state_items: [S008]
tags: [rendering, culling, user-report]
updated: 2026-12-22
created: 2026-12-22
---

# The hanging cable loses its segments

Two player reports (build 4161b69 on psxport 97e0fce8; 16:9, 60 fps, steady vertices and smooth geometry on): `20261220-204816` and `20261220-205101`. The cable from the junction box over the walkway shows one
short piece, which comes and goes as the camera moves, where the whole cable hangs when seen from the front
(report `20261220-205207` shows it whole).

## Cause and fix

`Cable_Draw`, in the mission module, drops a piece when both its ends are outside 0..512, the 4:3 picture, so in the wide
picture the cable ends short of the edge. `HangingCable` draws it natively and drops a piece only past the widened edges.

Seen 2026-12-22: in `205101` the cable runs from the box to the right edge of the picture, where the report shows one short
piece. In `204816` it is already loose from the near box (its first point lies below the walkway), so only its start is in
view, bottom right; that piece now reaches the edge too. A second line drawer of that module (`0x801426xx`) drops pieces the same way and is
unchanged; no picture has shown it cutting a line yet.
