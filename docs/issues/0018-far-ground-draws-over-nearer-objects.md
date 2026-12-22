---
id: 0018
title: Ground and walls draw over nearer things for some frames
status: open
state_items: [S009]
tags: [rendering, user-report]
updated: 2026-12-22
created: 2026-12-22
---

# Ground and walls draw over nearer things for some frames

Two player reports (build 4161b69 on psxport 97e0fce8; 16:9, 60 fps, steady vertices and smooth geometry on):

- `20261220-204614`: a triangle of pavement draws over the wooden platform the player stands on, though the platform is
  above and in front of it.
- `20261220-205039`: a pale panel behind the truck, right of the picture, comes and goes from one frame to the next.
