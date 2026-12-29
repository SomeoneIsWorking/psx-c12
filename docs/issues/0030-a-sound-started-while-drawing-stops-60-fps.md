---
id: "0030"
title: "Places that start a sound while drawing fall back to 30 fps"
status: resolved
symptom: "60 fps drops to 30 for as long as a sounding object is in view"
state_items: []
tags: [fps60,replay,audio]
created: 2026-12-29
updated: 2026-12-29
---

Found in the user's session of 2026-12-28 on the Ally: 411 intervals had no in-between. The redraw of `0x80038440` stops at a write to a sound
voice's volume (`0x1F801C14` to `0x1F801C64`), reached from the draw through `0x800384C0`, `0x800A5AA8`, `0x800863A8`, `0x8007CE2C`, `0x8006113C`:
the game sets a voice's volume while it draws. The redraw must leave that call out (it has no part in the picture) and go on.

Cause: a sounding object sets the pitch of its playing voice from its draw callback (`0x8007CCDC` and six more), through `Sound_SetPitch`
`0x800610B4`. That is the one sound call that writes the sound chip at once; `Sound_Play` and `Sound_SetParameter` leave it to the sound
update.

Fix: `DrawReplay` leaves `Sound_SetPitch` out of a replayed draw, which holds for all seven callers. Missions 4 and 5 ran at 60 fps without a refusal; the
place of the report was not reached, the fix rests on the code.

The log's 234 records "bakes an upload the replay cannot redraw" are the GAME OVER screen (seen with `die`): new random static each frame, which has
nothing in between.
