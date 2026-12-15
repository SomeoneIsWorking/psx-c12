---
id: 0008-the-frame-loop-is-not-owned
title: The frame loop is not owned
status: resolved
created: 2026-10-28
updated: 2026-12-16
---

# 0008 — The frame loop is not owned

Status (at filing): open, cadence owned (2026-10-28). Owner: `game/frame/frame_driver.cpp:FrameDriver::stepFrame`.

## What the code does
Each step runs the guest from its PC until libetc VSync `0x800A1758` exits as a frame boundary, resumes the VSync
continuation and commits `Timing::takeStepFields()` fields, with one SPU advance per field.

The gameplay loop is `FUN_80038094` (called from `FUN_8003736c` at `0x800375A8`). Per iteration it calls
`FUN_8009E52C(0)`, then `VSync(2)` at `0x800380FC` unless two or more VBlanks (`gp+0xCB4` less `gp+0x104`) already
passed, stores `gp+0x104 = gp+0xCB4`, and runs about 50 per-frame calls switched on `DAT_800F1B4C` while
`DAT_800F1B44 == 0`. Over the first-mission replay the waits are `VSync(2)` from the loop (`ra 0x80038104`, 4926 calls),
from module code (`ra 0x80121204`, 727) and from the loader `FUN_80010968` (`ra 0x80010A7C`, 257), and a few `VSync(0)`.

## Fixed: every VSync(2) was answered with one field
`StockVSync::serve` ended the turn and the driver committed one field whatever the argument, so the gameplay loop ran
one logic frame per field (60 Hz logic against retail's 30 Hz), and load turns that overran the field budget left the
boundary off the field grid (48 steps over the replay). Now `StockVSync` notes the wait (`Timing::noteVSyncWait`) and
the driver commits what it spans: n less the fields earlier no-wait steps already delivered since the last return, at
least the field the clock is in; a turn with no wait delivers the field edges it crossed. The driver's turn takes
`ExecutionBudget::untilFieldEdge`, ending on the next field edge (psxport `docs/presentation.md`, Frame fence and pacing).

Shown on `replays/first-mission/menu-to-mission-run-right-left.pad`, 6000 steps unpaced, `PSXPORT_DEBUG=fielddigest,presentseq`:

| | cadence (fields/parts) | steps off the field grid | present shots at fences 1000..6000 |
|---|---|---|---|
| before | 6000 × 1/1 | 48 (loads: steps 1, 9–23, 761–804, 1392) | `d8aaca09 00d57ecb 1f210377 ea059f5e 621f5f13 4068bc09` |
| after | 5909 × 2/1, 91 × 1/1 | 0 | identical |

Guest RAM hashes match up to step 1 and differ from step 2 on. That first pass delivered one guest VBlank per step,
not per field: `Timing::advanceDisplayFields` latched IRQ0 once per commit, so the VBlank handler (element `0x800EEDA0`,
handler `0x800B1188`) ran once per two-field step and the loop's VBlank counter `gp+0xCB4` (`0x800F08C4`) moved one per
step while the clock moved two fields (psxport `scratch/dispatch-cost/review-c12-vcount`: `0x192` at step 403, `0x25A`
at 603). psxport now delivers each field's VBlank before latching the next. Same replay, 700 steps unpaced
(`scratch/dispatch-cost/fix-c12-vcount`): the counter reads `0x304` at step 403 and `0x496` at 604, 402 VBlanks, and
the digest boundaries between those steps span 402.0 fields. Boot, 600 steps with `PSXPORT_DEBUG=irq`: 1167 IRQ0
raises, 1165 handler deliveries.

## Left
- The loop body still runs as guest code from its own PC; the driver owns the cadence at the replaced wait, not the
  per-frame update and draw. Driving the ~50 per-frame calls from the driver needs them identified one by one.
- The loop's skip branch (no wait when two VBlanks already passed) can only be taken when an iteration spans a turn
  that ran out without a wait: the VBlank counter moves at commits, never inside a turn.
- No console-oracle comparison of the 30 Hz cadence or of the skip branch.

## Transcripts (checked 2026-12-05)
No user report and no later agent work on C-12's frame loop after 2026-10-28; the 2026-11-17 C-12 pass confirmed the
loop's `VSync(2)` 30 fps logic and left the loop body unowned. Stays open.

## Resolution (2026-12-16)

The loop meets the workspace rule ("Each title owns its frame loop") the way Vagrant Story's does (psx-vagrant-story
issue 0054): `FrameDriver::stepFrame` begins the logic frame (`psx::frame::LogicFrame::begin`), runs the guest's
update and draw by resuming `Game_FrameLoop` to its next wait, the wait is replaced rather than emulated (`StockVSync`
notes `VSync(n)` with `Timing::noteVSyncWait` and ends the turn, so no guest wait runs), and the step commits
`Timing::takeStepFields()`, which ends an overrunning frame on the field the guest clock reached.

The update and draw stay guest code resumed to their waits on purpose: the iteration can wait inside its own body.
`Stream_PlayTrack` (`0x8005830C`, called from the loop for a pending track word `0x800F1B90`) runs
`StreamQueue_Drain` (`0x800582CC`), a `VSync(0)` loop until the stream queue gp+0xB48 is empty, which a host loop
calling the iteration's pieces could not resume (c12-decomp `docs/frame-loop.md`). No resident code spins on the
VBlank counter gp+0xCB4, so `Timing::noteFieldSpin` has nothing to replace. The skip branch is the hardware's: the
counter moves with each field a turn crosses, so an iteration that ran two fields without waiting skips its wait.

The driver now logs each turn that ran to the field edge without a wait (`PSXPORT_DEBUG=c12.fields`). Shown hidden and
unpaced on `replays/first-mission/menu-to-mission-run-right-left.pad`, 3000 steps (`scratch/frameloop/`): 50 such
turns, all in boot (steps 2-25) and the mission load (333, 763-808), at the loader's bit-stream decoder `0x800AFE34`,
the checksum `0x8009D580` and the load steps `0x80039290`/`0x80039508`, real work longer than a field; every gameplay
step after 808 ends at the loop's own `VSync(2)`. With `fps60=1`, `ires=0` and a 3840x2160 sink, `[playcheck] cadence:`
reads 0.50 logic ticks per vblank on 5203 of 5926 vblanks (two fields a frame, 30 fps logic).
