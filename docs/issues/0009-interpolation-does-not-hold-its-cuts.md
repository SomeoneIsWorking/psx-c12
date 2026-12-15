---
id: 0009-interpolation-does-not-hold-its-cuts
title: 60 fps interpolation does not hold its cuts
status: resolved
created: 2026-10-29
updated: 2026-12-16
---

# 0009 — 60 fps interpolation does not hold its cuts

Status (at filing): open (2026-10-29, narrowed 2026-11-15). Owner: `game/replay/draw_replay.h:c12::DrawReplay`.

## Done
The in-betweens replay `Game_Draw` (0x80038440, c12-decomp `docs/frame-loop.md`) with three inputs blended: the main
camera's source MATRIX, each object's MATRIX and each skeleton's animation clock, which the game's own sampler
interpolates between keys. In the first mission (`replays/first-mission/`, presents 1800–1900) the street, the
player's position and his run cycle and blade swing sit halfway between their ticks; the replay at t = 1 links the
real frame's ordering table word for word; a paced run advances 0.5 tick on 698 of 701 simulated 60 Hz vblanks. With
fps60 on and off the replay ends on the same guest RAM apart from four words that already part at frame 36 in the
front end, before any replay runs (an interrupt-time counter at 0x80105758 and three list links near 0x800F8024).

The replay links the main camera's two DR_ENV packets into its table as `Gfx_SwapAndSubmit` does, so a cutscene's
letterbox draw area and offset hold in the in-betweens (dropship briefing, fences 1372-1380: before, every real frame
was letterboxed and every in-between full screen).

## Left (2026-11-15)
- Cuts are not read from the title. The camera's source is always the rig (0x800F0930); in the first mission it jumps
  three times (by 4000, 6000 and 18982 units). Two jumps change the rig's controller (`g_CameraRig` +4) and fall
  under black fades outside the replayed intervals; the third is a shot change inside the dropship sequence, which
  snaps every tick (c12-decomp `docs/frame-loop.md`, Camera rig and controllers), so its declaration is the code
  that sets that record's shot. A camera whose source changes and an object or skeleton that changes are drawn
  as the later tick; a scripted switch that keeps the source matrix, or an in-level teleport, blends across the jump.
- An animation clock that wraps or changes track draws the later tick's pose for that in-between.
- The front-end divergence at frame 36 is not traced.

## Transcripts (checked 2026-12-05)
The 2026-11-17 C-12 pass tried a camera-cut check; it reported 0 of 1,790 camera draws unpaired (briefing included),
so it never fired, and was reverted unlanded. No user report on cuts; the user's 2026-12-05 report of no visible
interpolation is issue 0014. Stays open.

## Resolution (2026-12-16)

The camera's cuts are read from the game's own declarations (c12-decomp `docs/frame-loop.md`, Camera cuts).
`CameraMotion` (`game/replay/camera_motion.*`) wraps `Camera_Snap` (`0x80016BB4`) and `Camera_PlaceAround`
(`0x8001A87C`); outside a replay each call marks the snapped rig's transform, and the next sample of that transform
pairs with nothing, so the in-between into it draws the later tick's camera while objects and skeletons still blend.
A `Camera_SetAttributes` snap (a zone change it does not ease) and a placement (a level start, the mission's spawn)
are cuts as declared. The cinema's snap (`Cinema_ApplyCamera`, `ra 0x80047400`) is not one by itself: the briefing's
script keys its camera with an event that snaps every tick (303 snaps over ticks 1070-1371), so a cinema snap is a
shot change only past the named backstop `kCinemaShotCutDistance` (0x400 units on any axis of the position or the
look-at); the keyed motion moves at most 0x6F a tick and the shot changes 0x1618 or more.

Scene changes, warps and mission loads already hold: a load leaves a gap of more fields than `ReplayFrame` makes
in-betweens for, so nothing pairs across it.

Shown hidden and unpaced, `fps60=1`, `ires=0`, 3840x2160 sink, `replays/first-mission/`, `PSXPORT_DEBUG=c12.cut`:
cuts at ticks 1067 and 1070 (placement, briefing start), 1250 (the briefing's shot change) and 1394 (the mission's
spawn placement), none in the 1,600 gameplay ticks after; `[motion] camera: 1 of 1926 item draw(s) unpaired`, the
in-between into 1250's new shot. Fences 1249-1253 (`scratch/cuts/evidence/shot-change-1250-sheet.png`, real and
in-between presents in order): the in-between at fence 1252 shows the new shot whole, with the dropship between its
two poses, where it used to blend two shots. Cadence unchanged (0.50 ticks a vblank on 5203 of 5926).

## Left
- An object teleport inside a level (no load) still blends for one in-between; no title declaration for it is read.
- An animation clock that wraps or changes track draws the later tick's pose for that in-between.
- The front-end divergence at frame 36 is not traced.
