---
id: "0031"
title: "The picture still wobbles in places"
status: open
symptom: "corners and textures shake as the camera or an object moves slowly, with steady vertices and straight textures on"
state_items: []
tags: [render, wobble, user-report]
created: 2026-12-29
updated: 2026-12-29
---

The user, 2026-12-29: C-12 is quite good now, but the wobble is left. No scene was named, so find where it shows.

Issue 0016 mended one cause on the road. To do: play slow camera turns and walks through each mission's first rooms and look for draws whose corners
still land on whole pixels (their places are not known to the renderer) or whose texture bends; the framework can count both per draw. Look at the
player, his weapon, enemies, water, skies, the visor and the split near scenery first. Next in line for C-12, released together with plan 0009.
