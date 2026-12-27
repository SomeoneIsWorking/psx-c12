---
id: 29
title: The pause menu's Options row names a street
status: resolved
symptom: "In a mission the pause menu's third row reads City streets 1 instead of Options"
state_items: S027
tags: menu,pause,text
created: 2026-12-26
updated: 2026-12-26
---

# The pause menu's Options row names a street

Cause: `OptionsMenu` lent the text slot 0x12E to its label as one no game text fills. A mission's texts fill it with a place's name once
they are loaded, and which slots stay empty differs by mission.

Fix: `TextSlot::show` moves the label to the next empty slot when a game text takes its own. Seen in the first mission.
