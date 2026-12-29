---
id: 0034
title: The visor's target marks in the third-person shooter mode
status: done
created: 2026-12-29
---

# 0034 - The visor's target marks in the third-person shooter mode

Asked for by the user on 2026-12-29: what the visor shows about a target (its marks around the enemy and the readout of what it is) also shows over the
shoulder in the shooter mode (0009), on what lies under the crosshair. It uses the game's own drawing and data, follows the target in
in-betweens, and keeps the readout clear of Vaughan and the HUD.

Done 2026-12-29: `TargetMarks` opens the game's own HUD element for it over the shoulder; the readout goes away when nothing is under the crosshair.
Seen in missions 1, 5, 8 and 11 on enemies, crates, a turret and ammunition.
