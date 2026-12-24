---
id: 0004
title: Port options in the game options menu
status: done
state_items: [S014]
tags: [front-end, user-report]
updated: 2026-12-22
created: 2026-12-22
---

# Port options in the game options menu

Player report `20261220-205816` (build 4161b69 on psxport 97e0fce8; 16:9, 60 fps, steady vertices and smooth geometry on): the port's options belong in the game's own OPTIONS menu (CONTROLLER, SOUND, SCREEN
SETUP), drawn with its font and driven by its input. psx-tomba plan 0078 (`GameMenus`) is the worked example.

Built 2026-12-22 (`PortOptions`): OPTIONS lists DRAW DISTANCE and RIGHT-STICK CAMERA under SCREEN SETUP, in the game's font;
the menu starts higher so that every row clears the button help.
Seen worked with the pad: Right and Left step the distance 25, 50, 75, 50, and Cross turns the camera row off.

Replaced 2026-12-24 by one menu for all options (plan 0010).
