---
id: 0003
title: Widen the game over static
status: done
state_items: [S008]
tags: [widescreen, user-report]
updated: 2026-12-22
created: 2026-12-22
---

# Widen the game over static

Player report `20261220-205718` (build 4161b69 on psxport 97e0fce8; 16:9, 60 fps, steady vertices and smooth geometry on): the static behind GAME OVER fills only the 4:3 centre, and old picture shows in
the right margin. It should cover the whole canvas.

Built 2026-12-22 (`installStaticScreen`): from the report's state the static fills the whole wide picture, with the GAME
OVER box in the middle.
