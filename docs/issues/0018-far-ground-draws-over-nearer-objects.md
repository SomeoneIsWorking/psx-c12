---
id: 0018
title: Ground and walls draw over nearer things for some frames
status: resolved
state_items: [S009]
tags: [rendering, user-report]
updated: 2026-12-22
created: 2026-12-22
---

# Ground and walls draw over nearer things for some frames

Two player reports (build 4161b69 on psxport 97e0fce8; 16:9, 60 fps, steady vertices and smooth geometry on):

- `20261220-204614`: a triangle of pavement draws over the wooden platform the player stands on, though the platform is
  above and in front of it.
- `20261220-205039`: a pale panel behind the truck, right of the picture, comes and goes from one frame to the next.

## Cause and fix

The world and the models are sorted by whole-polygon depth, so a long pavement triangle whose middle is nearer than the
platform's draws after it. `installWorldDepth` gives the terrain pass and the models a depth per point
(`core.depthTest`), so the nearer surface wins at every pixel.

Seen 2026-12-22 from the first report's state: the pavement triangle over the platform is gone and the whole platform
shows.

The truck report (its last second of presents, `motion.png`): a pale far panel shows over the brick building right of the sky
and drops out for a few presents. Seen 2026-12-23 with the depth test, the camera turned by the mouse from that state over 24
consecutive presents one way and 19 steps the other, at the report's 400% distance: the building covers it throughout.
