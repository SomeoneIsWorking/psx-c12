---
id: 0027
title: One black frame after loading a state
status: resolved
state_items: [S022]
tags: [savestate, draw-distance]
created: 2026-12-26
updated: 2026-12-26
---

# One black frame after loading a state

With a longer draw distance, the first frame after a quick load showed only the HUD. The long ordering table lies in the title data
window, which states did not hold, so it was built again empty. States now hold the window (psxport 0246), and the mark that tells
whether the table fits the guest lies in it too. An older state still opens, with that one frame.
