---
id: 0014
title: No widescreen or interpolation when the user played it
status: investigating
symptom: the user saw neither widening nor 60 fps interpolation in the player build
state_items: [S008, S010]
tags: [widescreen, interpolation, user-report]
updated: 2026-12-05
created: 2026-12-05
---

# No widescreen or interpolation when the user played it

User, 2026-12-05, Fedora session (device of the play not stated): as with CTR, c-12 and Toy Story 2 had no widening or interpolation work when last checked.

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
