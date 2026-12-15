---
id: 0015-street-wedge-missing-at-the-left-margin
title: Ground and objects culled in the 16:9 margins
status: resolved
created: 2026-12-10
---

# 0015 — Ground and objects culled in the 16:9 margins

Status: fixed (2026-12-10, 7dc24f4 and 1b984e2). Owners: `c12::CellCollector` (`game/render/cell_collector.*`) for the ground, the bounds
screen tests (`game/render/bounds_screen_test.*`) for objects, actors and effects, and `game/widescreen/canvas_widening.*`
for the one widening rule they and the frustum and terrain pass share.

## Observed
Player report `20261210-084922` ("culling issues", build 215110e, pad frame 1963, present 1965), first mission street at 16:9 with the draw
distance at 50: a black wedge at x 0..11%, y 18..59% of the picture where the street and ground continue. The
report's draw list has no terrain polygon there, only the road strip to its right. The HEALTH bar drawn over the burning
crates is retail's own place: the guest draws its frame lines at native (24..133, 24..28) of the 512x240 window, the
4:3 picture's top left, unmoved by the canvas.

## Cause
The cell collector (`FUN_800684C0`) keeps a cell only when its box passes a GTE screen test: the corners project
through the camera rotation scaled by `0x801030B0` (x 0x1999 = 256/0xA0) into a 512x256 window. That x scale fits the
retail 0xA0 frustum half width to the window, so it is a 4:3 cull. The frustum corners were widened, which grew the
footprint walked, but this test still dropped every cell wholly inside a margin, so the terrain pass never saw them.

Objects had the same fault. Every object, actor and effect is culled by one of two bounding-volume screen tests
(`g_BoundsTypes` 0x801030F0, slot +4): the box test `0x800A9E78` and the sphere test `0x800AA130`. Both compare the
projected bounds with the drawing camera's 512x240 screen, so a model wholly in a margin was dropped.

## Fix
`CellCollector` writes the x scale as 0x1999 * 0xA0 / the widened frustum half width (`widenedHalfWidth`, the
one widening rule), for both the retail buffer and the draw-distance host list. At 4:3 it is 0x1999, the retail word.
The sphere test is native, with its left and right edges moved out by the canvas margin. The box test runs the guest
body with OFX moved right by the margin and the camera width grown by both margins; it reads no GTE flag, so this is
exact. At 4:3 the margin is 0: the override differential matched every sampled call over missions 5 and 8 (58,518 sphere,
107 box, 7 incomparable for interrupts). The margin and the frustum's half width come from one rule,
`widenedHalfWidth` (`game/widescreen/canvas_widening.*`), which replaced the terrain pass's own copy of it. Evidence in
`external/c12-decomp/docs/re-frontier.md` (world.cell-collector, world.bounds-screen-test).

## Proof
From the report state (`PSXPORT_LOAD_STATE`, the report's card copied, shot 30 pad frames on; ires 0, fps60,
3840x2160 sink, unpaced): before, the wedge is black; after, the street and the wreck behind it continue to the edge
(`psx-c12/scratch/c12cull/street_before_after.png`). Two runs of the fixed binary give byte-identical shots. Warp 0
(the first mission's start, another camera) showed the same wedge with the retail scale and fills with the fix
(`warp_m0_before_after.png`); warps 5, 12 and 17 (a yard, a tunnel, a hangar) are pixel-identical either way, so the wider test adds only cells that reach the canvas.
Objects: warp 6 (mission 8, the plaza), four shots 100 frames apart. With the retail tests, the second security camera
at the right edge is missing and only its yellow beam draws; with the fix its body is drawn
(`object_margin_before_after.png`). Two runs of the fixed binary are byte-identical at all 12 shots, and warps 3 and 9
are pixel-identical with and without the fix.

Rechecked 2026-12-15 on HEAD: the report's state no longer loads (an older GPU layout), but its `repro.pad` on a copy of
its card still replays from boot to the same place, shot at pad frame 1963 (same settings, unpaced). The street, the
road markings and the car behind the crates reach the left edge where the report has the black wedge
(`psx-c12/scratch/culling/report_vs_head.png`, report left, HEAD right).
