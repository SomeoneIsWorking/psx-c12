---
id: 28
title: The farthest terrain is missing with a long view
status: resolved
symptom: "At the Farthest draw distance the last buildings of a street are black"
state_items: S022
tags: draw-distance,terrain,packets
created: 2026-12-26
updated: 2026-12-26
---

# The farthest terrain is missing with a long view

Cause: the terrain is drawn nearest cell first into the game's packet pool, and the pass stops when the pool is full
(psxport plan 0305).

Fix: with the long table in use, a terrain packet that finds less than 0x8000 bytes free after it is kept on the host
(`FarPackets`) and drawn at its table entry when the long table goes into the camera's own; the bytes left free are for the
objects drawn later. At the Vanilla distance nothing changes.

Seen at 16:9 in the first mission's street, one state in the build before and after: the building at the end of the street,
black before, stands there (about 1070 packets are kept). Missions 0, 2 and 17 pass the pool's end; the others looked at do not.

Looked at with it, no defect of the port: the GAME OVER static is as dense and bright at 4:3 as at 16:9; the black upper left of
the second mission's opening is in the 4:3 picture too.
