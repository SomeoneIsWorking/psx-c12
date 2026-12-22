---
id: 0017
title: Mission messages play one after another with no cause
status: resolved
state_items: [S005]
tags: [audio, cd, user-report]
updated: 2026-12-22
created: 2026-12-22
---

# Mission messages play one after another with no cause

Player report `20261220-204529` (build 4161b69 on psxport 97e0fce8; 16:9, 60 fps, steady vertices and smooth geometry on). In the first street a spoken line ends and another starts at once, then another, with
nothing in play that asks for it. The player has seen the same in the Spider-Man port.

## Cause

Each XA channel of the speech file holds many clips, one after another, with end marks between them: data sectors
(0x160 and the channel number) that `Stream_ReadyCallback` (`0x80057E8C`) asks to copy. The copy's end calls
`Stream_DataCallback` (`0x80057EC0`), which queues the Pause. The game registers it with `DMACallback`, whose table is in
guest memory (`0x800EEE74`), but the port had not told psxport about the table, so the end of every copy was dropped. From
the report's state, 98 end marks of the playing channel are copied and no Pause follows: the disc reads on into the next
clips of the channel.

Fix: `Runtime` binds the table (`psx::hle::StockDmaCallbacks`). It also delivers the ends of the sound uploads (channel 4).

Seen 2026-12-22 from the report's state: at the line's end mark the drive is paused, the stream that was playing before it
is found and read again, and for the rest of the 900 frames nothing else is started.
