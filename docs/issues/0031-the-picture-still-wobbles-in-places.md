---
id: "0031"
title: "The picture still wobbles in places"
status: resolved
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

**Report 20261229-124206** (v0.3.6, every correction on, mission 1 by the ladder): the painted line on the right wall is
straight, then bends at one corner as the player nears it.

**Cause.** `World_DrawMeshPass` splits a near polygon and slides each new corner from the middle of its edge on the screen to
where it projects, by the polygon's size (`INTPL` in `buildSubdivisionVertex`). With the console's flat texturing the middle of
the edge is where that texel was, so the split does not show. Perspective texturing has the texel at the projection from the
start, so the slid corner bends the wall, and the bend moves with the camera. It covers every near wall, floor and prop of the
level mesh, and with the setting off the flat texturing bends them instead, so no setting helped.

**Fix.** A new corner is where it projects whenever the polygon has a depth and perspective texturing is on.

Filmed from the report's state, walking in and back: the line stays straight through every split. Not released yet.
