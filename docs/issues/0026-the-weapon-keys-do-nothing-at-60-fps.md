---
id: 0026
title: The keys for weapons 1 to 6 and Previous Weapon do nothing with 60 fps on
status: resolved
state_items: [S014]
tags: [input, interpolation]
created: 2026-12-25
updated: 2026-12-25
---

# The keys for weapons 1 to 6 and Previous Weapon do nothing with 60 fps on

`WeaponChoice` runs where the HUD draws the weapon. An in-between draws the HUD first, took the press, and its weapon change was put
back with the rest of the in-between. The press is now left for the real frame. The save terminals' autosave has the same rule.
