---
id: 0014
title: No widescreen or interpolation when the user played it
status: resolved
symptom: the user saw neither widening nor 60 fps interpolation in the player build
state_items: [S008, S010]
tags: [widescreen, interpolation, user-report]
updated: 2026-12-16
created: 2026-12-05
---

# No widescreen or interpolation when the user played it

User, 2026-12-05, Fedora session (device of the play not stated): CTR, C-12 and Toy Story 2 showed no widening or interpolation when last played.

`docs/project-state.md` rows S008 and S010 claim partial widescreen and interpolation. The user's play outranks those
measurements: find why the player's build (the launcher's `build/player`, the installed shortcut, the player's own
settings) shows neither, reproduce it as the player starts the game, and fix it; then correct the state rows.

## Transcripts (checked 2026-12-05)
The report is from today; no fix and no later user word yet. Stays open.

## Cause found (2026-12-05)

`tools/run.py` launched `build/player/c12_port` while the player build writes `build/player/bin/c12_port`, so `./run.sh`
built a fresh binary and then ran a stale one from the old layout (dated 2026-11-13, before this title's widescreen
and interpolation work). psxport's `port.launcher.build_product` now returns the program it built and every title's
launcher passes that to `exec_product`; the launcher resolves `build/player/bin/c12_port`. Open until the
player's next run shows widening and in-betweens.

## Resolution (2026-12-16)

The player's desktop shortcut (`dev.someoneisworking.c12.desktop`) runs `run.sh` with `PSXPORT_RUN_BUILT=1`, so it
launches `build/player/bin/c12_port`, the program `port.launcher.build_product` returns, without building; the stale
`build/player/c12_port` of the old layout is no longer launched. A shown window opens with `aspect` auto and `fps60`
on unless the settings file says otherwise (psxport `Mods::init`). The player build was rebuilt from `fb23262`
(`bootstrap.py --prepare-only`) and run hidden with the same values (`PSXPORT_ASPECT=3`, `PSXPORT_FPS60=1`, `ires=0`,
3840x2160 sink) on `replays/first-mission/`: the log reads `per-object interpolated 60fps on` and `native picture:
aspect=1 native_width=512 render_width=684`, presents 1900-1902 fill the 16:9 sink with street (sheet
`scratch/issue0014/evidence/player-build-1900-sheet.png`), and each in-between lies between its real neighbours (mean
grey difference 1.49 to the earlier and 2.03 to the later where those are 3.03 apart; 1.58 and 1.62 where 2.68).
