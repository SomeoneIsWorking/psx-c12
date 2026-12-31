---
id: 0009
title: A third-person shooter mode, in camera and controls
status: in-progress
state_items: [S026]
tags: [camera, input, user-request]
updated: 2026-12-29
created: 2026-12-23
---

# A third-person shooter mode, in camera and controls

Asked for 2026-12-23: a mod that makes C-12 play as a third-person shooter in its camera and controls, after any known one.
The user asked for it to be built next, together with the wobble (issue 0031), in one release (2026-12-29).

The model is Gears of War, without its cover system: the camera close behind the right shoulder, Vaughan always facing where it
looks, a crosshair in the middle, the left trigger to aim closer and the right trigger to fire.

## What changes for the player

| | Now | In this mode |
|---|---|---|
| Camera | follows and swings round behind Vaughan | stays where the player points it, over his right shoulder |
| Right stick, mouse | orbits; stick right turns the view left | looks; right turns the view right, up looks up |
| Left stick, WASD | turns Vaughan and runs that way | runs relative to the view; sideways and back are strafes |
| Aiming | the game's own target choice, or the first-person visor | whatever is under the crosshair |
| Left trigger, right mouse button | - | held: closer camera, slower turning, walking pace |
| Right trigger, left mouse button | - | fires |

Every other action keeps its function and gets a button within reach of the sticks. The visor stays: it reads out what it looks
at, and puzzles use it.

## Keyboard and mouse, with the mode off and on

Decided by the user, 2026-12-24: C-12 gets one set of keyboard and mouse controls, planned as if it had been made for a PC, and the
mode changes only what the right mouse button does. W A S D move and the mouse looks; the other actions sit around them and on
the mouse (psxport plan 0282 has the table, `game/runtime/controls.cpp` the keys).

- Mode off: holding the right button is the first-person aim the game already has. The visor is up while R2 is held, so `aim` is R2.
- Mode on: holding it goes into the third-person aim of step 4, and the visor needs a key of its own.

The left button fires in both. Every key can be changed. These controls are in the port with the mode off (`docs/controls.md`), and the left trigger aims as the
right button does.

## What is known

- `StickCamera` and `VisorAim` already own the follow camera's manual targets and the visor's whole view, stick and mouse
  included. The left stick already moves Vaughan relative to the camera, by how far it is pushed.
- `VisorAim_Update` turns Vaughan's body with the view (body +0x1A, flag 4) and publishes the aim direction, so the game has
  a path from a free view to a shot.
- `Target_Pick` (`0x80041980`) finds what lies along a direction, walls included. The visor uses it.
- `CameraMotion` blends the camera for 60 fps from its matrix, whoever wrote it.

## What the game turned out to have

c12-decomp `docs/player-and-weapons.md` has the evidence.

- The lock-on strafe (`Player_Move` with its second argument) turns the torso all the way to an aim point while the legs go the way
  he moves, or backwards. There is no side step animation. The mode moves him through it and sets the pace itself.
- Shots go along the weapon object's matrix. The visor already turns that to the point under its crosshair; the mode does the same.
  Rockets fly straight in the game; the five of weapon 3's second attack steer after the enemy that was under the crosshair at
  their launch. A second attack works once its weapon is charged. Weapon 1 is a blade: it stays in the hand that swings it.
- Many play areas fix the angles of the follow camera, so "the stick may turn it" is no test for who has the camera. The mode has
  it wherever the game's camera follows Vaughan and he is on his feet.

## What was open before it was built

- Where the player's update turns him into the direction he runs, and whether a strafe or backward run animation exists. If none
  does, the legs run the way he moves and the upper body turns to the aim, provided the skeleton allows it.
- How a shot fired outside the visor takes its target and direction, for each weapon, and for grenades.
- The follow camera's collision, which a close camera needs indoors.
- Gyro aim (psxport plan 0317) belongs in this mode; leave the look input open to a third source.
- Climbing, crates, turrets, ladders and scripted shots: each keeps the game's own camera and controls.

## Order

1. The camera over the shoulder with the crosshair, in the first street.
2. Movement relative to the view, with Vaughan facing it.
3. Shots along the crosshair, checked on each weapon. The crosshair marks an enemy under it.
4. The aim button, the trigger layout, mouse and keyboard.
5. The handovers to the visor, turrets, climbing and cinemas; then a played mission.

All five steps are in (2026-12-29). Seen in play: the visor, dying, the setting turned on and off, a ladder climbed to its top and left, a crate
held, a mounted gun taken and left, a scene in the middle of a mission, enemies killed with the crosshair, and the first streets of mission 1.
Vaughan and whoever stands within about their own height of the camera fade out; a big enemy a little farther off still covers a side.
Still to be seen: a whole mission.

It is one row on the Gameplay page, off by default; off is the present game. Damage, enemies and level data are unchanged. Aiming by
hand changes the difficulty, so a light aim assist on the pad is judged at step 3.

Decided 2026-12-29: Lock On is not offered while the mode is on.

## Shared with Toy Story 2 (2026-12-31)

The camera behind the shoulder and its walls, stick and mouse as one look, and the view's angles are psxport's
`runtime/psx/shoulder/` now (psxport plan 0342), for Toy Story 2's mode uses them too. Framing, easing, shake, walking, aiming and the marks
stay here. Seen in mission 3 on the shared code: looking with stick and mouse, walking, the closer aim, an attack.
