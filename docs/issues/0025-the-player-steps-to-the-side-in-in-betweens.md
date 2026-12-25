---
id: 0025
title: The player steps to the side and back in the in-betweens of a fast camera turn
status: resolved
state_items: [S010]
tags: [interpolation, camera]
created: 2026-12-25
updated: 2026-12-25
---

# The player steps to the side and back in the in-betweens of a fast camera turn

Measured in a take of the trailer (`tools/trailer.py camera`, plan 0011): first street, 16:9, 60 fps, 1920x1080, he stands still and the
right stick turns the camera. A patch of his back, followed from picture to picture:

- Pictures 46 to 58, while the camera also comes closer: -2.1 3.6 -0.7 3.0 -1.5 4.8 0.0 4.4 0.3 3.2 pixels sideways. Each in-between
  draws him about two pixels beside the halfway point. The street behind him moves in equal steps in the same pictures.
- Pictures 125 to 235, on the other side of him and at one distance: 0 to 2.5 pixels, all to the same side.

An original pixel is 4.5 pixels wide here. The background's steps of about 26 pixels a picture hide it from a casual look.

## Cause and fix

The camera's position was blended in a straight line, but it goes round the player: with the turn and the approach together the point it
looks at left the middle of the picture. And the place was rounded to whole units, half a unit being a pixel. `CameraMotion` now
keeps the look-at evenly moving in the view and takes the whole place that shifts it least. The same turn: at most 0.5 pixels beside the
halfway point at 1080p, 1.7 before.
