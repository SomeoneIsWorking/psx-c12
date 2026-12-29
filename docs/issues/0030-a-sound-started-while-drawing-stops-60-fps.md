---
id: "0030"
title: "Places that start a sound while drawing fall back to 30 fps"
status: open
symptom: "60 fps drops to 30 for as long as a sounding object is in view"
state_items: []
tags: [fps60,replay,audio]
created: 2026-12-29
updated: 2026-12-29
---

Found in the user's session of 2026-12-28 on the Ally: 411 intervals had no in-between. The redraw of `0x80038440` stops at a write to a sound
voice's volume (`0x1F801C14` to `0x1F801C64`), reached from the draw through `0x800384C0`, `0x800A5AA8`, `0x800863A8`, `0x8007CE2C`, `0x8006113C`:
the game sets a voice's volume while it draws. The redraw must leave that call out (it has no part in the picture) and go on.

The same log names 234 records whose chain "bakes an upload the replay cannot redraw".
