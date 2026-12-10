---
id: 0015-street-wedge-missing-at-the-left-margin
title: A black wedge of missing street at the 16:9 left margin
status: resolved
created: 2026-12-10
---

# 0015 — A black wedge of missing street at the 16:9 left margin

Status: fixed (2026-12-10). Owner: `c12::CellCollector` (`game/render/cell_collector.*`).

## Observed
User report "Culling issues" (2026-12-10, build 215110e, present 1965), first mission street at 16:9 with the draw
distance at 50: a black wedge at x 0..11%, y 18..59% of the picture where the street and ground continue. The
report's draw list has no terrain polygon there, only the road strip to its right. The HEALTH bar drawn over the burning
crates is retail's own place: the guest draws its frame lines at native (24..133, 24..28) of the 512x240 window, the
4:3 picture's top left, unmoved by the canvas.

## Cause
The cell collector (`FUN_800684C0`) keeps a cell only when its box passes a GTE screen test: the corners project
through the camera rotation scaled by `0x801030B0` (x 0x1999 = 256/0xA0) into a 512x256 window. That x scale fits the
retail 0xA0 frustum half width to the window, so it is a 4:3 cull. The frustum corners were widened, which grew the
footprint walked, but this test still dropped every cell wholly inside a margin, so the terrain pass never saw them.

## Fix
`CellCollector` writes the x scale as 0x1999 * 0xA0 / the widened frustum half width (`widenedFrustumHalfWidth`, the
one widening rule), for both the retail buffer and the draw-distance host list. At 4:3 it is 0x1999, the retail word.
Evidence in `external/c12-decomp/docs/re-frontier.md` (world.cell-collector).

## Proof
From the report state (`PSXPORT_LOAD_STATE`, the report's card copied, shot 30 pad frames on; ires 0, fps60,
3840x2160 sink, unpaced): before, the wedge is black; after, the street and the wreck behind it continue to the edge
(`psx-c12/scratch/c12cull/street_before_after.png`). Two runs of the fixed binary give byte-identical shots. Warp 0
(the first mission's start, another camera) showed the same wedge with the retail scale and fills with the fix
(`warp_m0_before_after.png`); warps 5, 12 and 17 (a yard, a tunnel, a hangar) are pixel-identical either way, so the wider test adds only cells that reach the canvas.
