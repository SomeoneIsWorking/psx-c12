---
id: "0032"
title: "The turret's interface is not laid out for the wide picture"
status: resolved
symptom: "on a mounted gun the sight, frame and readouts keep their 4:3 places in widescreen"
state_items: []
tags: [widescreen, hud, user-report]
created: 2026-12-29
updated: 2026-12-29
---

Reported by the user on 2026-12-29. To do: every mounted gun's screen at 16:9: whatever covers the edges reaches the picture's sides, the
readouts go to the sides as the HUD does, the sight stays round and in the middle.

**Cause.** `MountedGun_DrawFrame` draws the frame from x 0 and x 512, the sides of a 4:3 picture.

**Fix.** `VisorFrame` moves each line of it to the drawn picture's side it belongs to, as it does for the visor's.

Seen at 16:9 on mission 5's laser turret, turned and fired: the frame reaches both sides, the sight stays in the middle in its own shape. The heat
gauge is the only readout, and the game has it in the middle.
