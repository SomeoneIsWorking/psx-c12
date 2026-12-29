# C-12's controls

What the player does, and why each action sits where it does on keyboard and mouse, controller and touch screen. The keys are
`game/runtime/controls.cpp`; every one can be changed in the port's menu (Options, Controls). Sources: the published button list
([psxdatacenter, SCES-03364](https://psxdatacenter.com/games/P/C/SCES-03364.html)) and the decomp.

## From moment to moment

Vaughan runs through streets and corridors, seen from behind. Cyborgs shoot from a distance and he shoots back while he keeps moving;
between fights he looks for switches, crates to push, ammunition and the way on.

- **All the time:** run and turn the camera.
- **In every fight:** fire, held for as long as the target stands, and move at the same time. The game picks the target in front of him.
  Lock On holds that target and makes him strafe around it.
- **Often:** aim through the visor (first person), change weapon, crouch behind cover, the second attack, use and push things.
- **Now and then:** shield, inventory, pause. The visor also reads out what it looks at, which some puzzles need.

| action | button | held or tapped | with what |
|---|---|---|---|
| Fire | Cross | held | moving, aiming, Lock On |
| Aim (visor) | R2 | held: it is up only while the button is down | looking, Fire |
| Lock On, Strafe | R1 | held | moving, Fire |
| Second Attack | Square | tapped | moving |
| Use, push and pull | Cross | held to push | moving |
| Crouch | Circle | tapped: down, and up again | - |
| Shield | Triangle | held: it is up only while the button is down | moving |
| Next weapon | L1 | tapped | moving, Fire |
| Inventory, Pause | Select, Start | tapped | nothing |

## Keyboard and mouse

| action | keys | why there |
|---|---|---|
| Move | W A S D, arrows | |
| Look | mouse | |
| Fire | left button, J | under the finger that also aims |
| Aim | right button, V | held while the left one fires, as in any shooter |
| Lock On, Strafe | Left Shift | held with the little finger while W A S D strafe |
| Second Attack | Q, middle button | a tap beside W |
| Use, Push, Pull | E | beside W and D, so he can push while walking |
| Crouch | C, Left Ctrl | |
| Shield | F | held beside D, so he can go on moving |
| Next, Previous Weapon | wheel down, wheel up, R | |
| Weapon 1 to 6 | 1 to 6 | straight to a weapon he carries; the original only steps through them |
| Confirm | Space, Enter | menus and story text wait for Cross, not Start, so Enter is not Pause |
| Back | Backspace | |
| Inventory | Tab, I | |
| Pause | Esc, P | Esc also closes the pause menu, and goes back one step on its pages |
| Skip a scene | Esc, Enter, Space | A, B or Start on a controller too; the corner names Enter while one begins |
| Speed Up | the key left of 1 | held; the game uses Tab, which other games have for it |
| Quick Save, Quick Load | F5, F9 | where PC games have them |

Fire, Use and Confirm are the same button in the game, so each of the three does the others' work; three keys let each hand find
the one it expects. K, L, J, I are where versions before had them.

## Controller

Left stick moves, right stick is the camera. **Left trigger aims, right trigger fires.** A confirms, uses and pushes (it fires too), B crouches, X
is the second attack, Y the shield, the left bumper the next weapon, the right bumper Lock On, View the inventory and Menu pauses. Only
Aim and Fire moved from the original, where they were R2 and Cross. The original's L2 does nothing.

## Touch screen

A stick stands where the left thumb lands. Dragging anywhere else turns the camera. Around the right thumb: Fire, large, and Aim above
it; Second Attack, Shield and Crouch on an arc around them. **Fire also uses, pushes and pulls**: all three are the game's Cross, so
they need one button. Next Weapon comes up beside Crouch once he carries a second weapon. Pause and inventory are small, in the top
right corner, and the port's menu is reached from the pause menu.

- **Lock On** is off until the player adds it (Options, Controls, Move Touch Buttons): on a touch screen the visor finds the target.
- **Aim and Lock On** stay on after a tap and go off with the next, because the thumb that would hold them has to look and fire. A
  longer press lets go with the finger.
- The finger on **Fire** or **Aim** also turns the camera.
- Every button can be moved, taken off and resized (Options, Controls).

## The third-person shooter mode

Off by default (Gameplay, Third-person shooter; plan 0009). The keys stay where they are; what they do changes in this:

| | With the mode on |
|---|---|
| Mouse, right stick | look: the camera stays where it is pointed, over the right shoulder |
| W A S D, left stick | move relative to the view; Vaughan keeps facing the crosshair |
| Aim (right button, left trigger) | held: a closer camera, slower turning, a walking pace |
| Fire (left button, right trigger) | shoots at the crosshair; the visor's marks and readout show what is under it |
| **T, right stick click** | the visor, up with one press and down with the next; Aim also takes it down |
| Lock On | nothing, and its touch button is away: the crosshair chooses the target |

Holding a crate, forward pushes and back pulls. The Shield button leaves a mounted gun.

Climbing, pushing crates, mounted guns and scenes keep the game's own camera and controls.
