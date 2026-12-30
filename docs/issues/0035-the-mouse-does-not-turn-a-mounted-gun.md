---
id: "0035"
title: "The mouse does not turn a mounted gun"
status: resolved
symptom: "on a mounted gun only W A S D or the arrows turn it; the mouse does nothing"
state_items: []
tags: [input, mouse]
created: 2026-12-29
updated: 2026-12-30
---

Cause: `VisorAim` turned only the visor he wears (`g_VisorMode` 1); on a gun (2) the guest's own update ran, which reads the left
stick and the d-pad.

Fix: `VisorAim::updateGun` adds the mouse, one angle unit a count after the sensitivity, and the right stick to the gun's angles before
the guest's update, within the limits in the gun's state (`MountedGunState`), keeps the fractions, and runs the gun's motor up as a
guest turn does. The follow camera behind the gun takes neither.

Seen 2026-12-30, mission 5 (`warp 3`, `place 1334 -1204 6362`, `gun`): 100 counts right turn it 100 units, 30 up 30, 3000 right stop
at its limit of 1024, 80 single counts at 25% turn 20; the right stick turns it both ways and the left stick still does. The visor and
the shooter mode turn by the same angles (the shooter's held aim by 0.6 of them, as made in plan 0009).
