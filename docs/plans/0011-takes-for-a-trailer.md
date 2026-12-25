---
id: 0011
title: Takes for a trailer
status: in-progress
created: 2026-12-25
updated: 2026-12-25
---

# Takes for a trailer

The C-12 part of psxport plan 0294: the takes only. Music, cut, captions and upload are psxport's.

`tools/trailer.py` films every take again with one command (its docstring has the use), through psxport's `tools/port/film.py`. A take starts
from a moment: a warp, the mission's opening scene skipped with Cross, and the state saved. Two takes that are compared load the same moment,
get the same input at the same picture, and must end with Vaughan in the same place, else they are filmed again. They show v0.3.6.

## Where it stands (2026-12-25)

No take is filmed: all 21 of `tools/trailer.py --list` are missing, and the takes as written have not been run. The trial was stopped in the
Ally's queue before it began.

Known: a build of b5aff34 (v0.3.6) works on the Ally, and the arrival (new game, then warp) worked for the missions of a survey at 480x270,
except mission 7, which showed the title. It chose the street (0), tunnel (2), courtyard (6), street with a tank (10), night road (11), green
gate (15) and core (18). Missions 19 and 20 start behind a closing door.

Next:

1. Try them at `--size 960x540` and look at each. Guesses to check: that three presses of Cross end the opening scenes, that the action is eight
   rows down in Controls (`controls(8)`), the places of the touch buttons, and which draw distance pair, street or road, shows more.
2. Keep away from the walkway (issue 0021) and the keycard console (issue 0023).
3. Film all takes at 1920x1080, look at a contact sheet of each, write their useful picture ranges here, set the status, and delete the trials
   and the Ally tree.
