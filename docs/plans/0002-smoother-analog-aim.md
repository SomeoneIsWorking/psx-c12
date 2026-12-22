---
id: 0002
title: Smoother analog aim
status: done
state_items: [S023]
tags: [input, user-report]
updated: 2026-12-22
created: 2026-12-22
---

# Smoother analog aim

Player report `20261220-205311` (build 4161b69 on psxport 97e0fce8; 16:9, 60 fps, steady vertices and smooth geometry on): aiming in the visor view with the stick is coarse. The aim should follow the stick in
proportion to its deflection, with small steps near the centre, at the drawn frame rate as well as the logic rate.

Built 2026-12-22 (`VisorAim`): the view turns with the stick's deflection, 2 steps a tick at a light push and 22 at a firm
one, evenly, and eases out in five ticks. A held d-pad direction gathers speed over 14 ticks. Measured from the report's
state by watching the yaw word (`0x800F14BC`).
