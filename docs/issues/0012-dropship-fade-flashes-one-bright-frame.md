---
id: 0012-dropship-fade-flashes-one-bright-frame
title: The dropship sequence's fade to black shows one bright frame
status: resolved
created: 2026-11-15
---

# 0012 — The dropship sequence's fade to black shows one bright frame

Status: fixed (2026-12-15, psxport 801473ed). Owner: psxport `render/render_present.cpp:RenderState::presentInputs` (`PresentInputs::blanked`, planned by `present/present_plan.h:planPresent`).

## Observed
`replays/first-mission/menu-to-mission-run-right-left.pad`, unpaced, ires 0, 4K sink, presents from fence 1384: the
dropship cutscene fades to black by fence 1386, fence 1390 shows the letterboxed dropship at full brightness (mean
luma 32.5 against 0.0 on both sides), and fences 1391-1393 are black again before the mission fades in. The same
present shows with `PSXPORT_FPS60=0`, so interpolation is not the cause.

## Cause
The guest turns the display off around the load: `GP1(03)` off before fence 1388 and on again after 1393. During
that hold it moves the display start back to buffer 0 (`GP1(05) 05000000` before 1391), which still holds a
full-brightness dropship frame. On a PlayStation a display that is off scans out black. psxport kept the GP1(03) bit
(`DisplayArea::enabled`) but no present read it, so fence 1391 showed that buffer.

## Fix
`RenderState::presentInputs` sets `PresentInputs::blanked` when the display is off. `planPresent` then scans out no
rows, so the composite is black, and the record shot does the same. Every title reaches GP1(03) through its own
libgpu `SetDispMask`; psxport writes it nowhere itself.

## Proof
The same replay and settings, presents from fence 1380 (`scratch/culling/fade/`): with fps60 off, mean luma is 0.0 from
1387 to 1394, where fence 1391 was 33.3. With fps60 on, all 27 presents 1380-1396 fade down monotonically and stay at
0.0 from 1387 to 1394. Tomba! 2 (its title screen at pad frame 2400) and Spyro 1 (boot to
1200) still present their pictures with the change.
