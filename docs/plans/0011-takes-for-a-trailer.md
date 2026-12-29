---
id: 0011
title: Takes for a trailer
status: done
created: 2026-12-25
updated: 2026-12-25
---

# Takes for a trailer

The C-12 part of psxport plan 0294: the takes only. Music, cut, captions and upload are psxport's.

`tools/trailer.py` films every take again with one command (its docstring has the use), through psxport's `tools/port/film.py`. A take starts
from a moment: a warp, the mission's opening scene skipped with Cross, and the state saved. Two takes that are compared load the same moment,
get the same input at the same picture, and must end with Vaughan in the same place, else they are filmed again. They show v0.3.6.

## The takes (2026-12-25)

All 18, at 1920x1080 and 60 pictures a second, from a build of main (v0.3.6 and documents) with psxport of the day. Each was looked at as a
contact sheet (`scratch/film/takes/sheets/`), and both takes of every pair ended with Vaughan in the same place. Music and speech are at 0; the
sound was measured, not listened to.

| take | useful pictures | shows |
|---|---|---|
| `wide_43`, `wide_169` | 60-335 | the first street, the burning barricade ahead; the gauge moves to the side |
| `wide2_43`, `wide2_169` | 70-260 | out of a gateway into a street with a tank, an enemy's red beam across the road |
| `fps_30`, `fps_60` | 60-320 | a run through the courtyard, pillars passing close by |
| `sharp_native`, `sharp` | 20-330 | the tunnel, Vaughan close; dark, so cut to a detail |
| `distance_vanilla`, `distance_far` | 215-300 | the camera turns to the end of the street: black, or barricade, fires and buildings (also 1-45) |
| `camera` | 125-245 | the right stick turns the camera round him |
| `options` | 20-440 | Options with Esc, Controls, Aim put on T |
| `touch` | 20-330 | stick, a drag that turns the camera, Fire, Second Attack, Shield |
| `quick` | 1-440 | saved at 10, runs off, loaded at 300 |
| `speed` | 1-160 | the street at three times the speed; a hint box of the game comes at 155 |
| `end_street`, `end_road`, `end_tunnel` | 1-420 | he stands still: fires, a night road, a tunnel |

The street moves in equal steps in every measured 60 fps take. He himself does not while the camera turns fast and comes closer (issue 0025):
`camera` before 125 is left out for that.

Left out: mission 15 (he is killed while he waits), mission 18 (attacked while he stands), missions 19 and 20 (they start behind a closing door).

`tools/trailer.py` steered the player by scripted button presses and was removed on 2026-12-30: nothing simulates a press (psxport issue
0326). The next takes come from the title's own demos and from commands. What follows is how the first ones were made.
