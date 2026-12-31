# C-12: Final Resistance Revamped

Play *C-12: Final Resistance* on your PC, from your own PlayStation disc.

![The same view at the original 4:3 and at 16:9, which shows more of the street](docs/media/widescreen-comparison.png)
*The original 4:3 and 16:9: the wider view shows more of the street.*

## What the port adds

- **Widescreen.** The view is wider and shows more of the level. Nothing is stretched, and the gauges stand at the sides.
- **60 fps.** The original runs at 30; the frames in between are drawn from the game's own movement.
- **See further.** The street and its buildings are drawn twice as far away. The menu also has the original distance and four times it.
- **Right-stick and mouse camera**, each with its own invert settings. The mouse also aims the visor, and both turn a mounted gun.
- **Third-person shooter mode,** if you want it: the camera stands over the shoulder and shots go to the crosshair. Off until it is
  turned on under Options.
- **Straight textures.** Roads and walls no longer bend and swim as they do on the PlayStation.
- **Sharper picture.** 3D is drawn at up to 8 times the original resolution.
- **Quick save and quick load** at any moment, with F5 and F9.
- **Autosave and Continue.** Where the original stops between chapters to ask about saving, the game saves by itself.
  It also saves when you walk up to a save point. The title menu starts with Continue.
- **Clear visor.** An option gives a clear view through it.
- **Speed up.** The game runs two, three or four times as fast while a key is held.
- **Touch controls** with buttons made for the game, shown at the first touch.
- **Steady 3D.** Textures stay straight and edges still; one switch in the menu brings the console's look back.
- **Updates itself.** The menu says when a newer version is out, and installs it when you ask. On Windows and Linux.

## What you need

A disc image of the game. No game files come with the download.

| Game | Version | Disc | CRC32 |
|---|---|---|---|
| C-12: Final Resistance | USA | `SCUS_946.66` | `C6EF3D1F` |

Other regions and revisions are refused. The image can be a `.chd` or a `.bin`/`.cue`. The CRC32 is that of the disc's
raw data track, the `.bin` file; a `.chd` file has a different one.

## Play

1. Download the file for your system from the [latest release](https://github.com/SomeoneIsWorking/psx-c12/releases/latest):

   | System | File |
   |---|---|
   | Windows 10 or 11, 64-bit | `-windows-x86_64.zip`: unpack it and open the `.exe` |
   | Linux, 64-bit, Steam Deck included | `.AppImage`: make it executable and open it |
   | macOS 13.3 or later | `-macos-arm64.zip` for Apple silicon, `-macos-x86_64.zip` for Intel: unpack it and open the app; macOS asks you to allow it the first time |

2. The first screen asks for your disc image. Choose it once; the program remembers it.

   It needs a graphics card with Vulkan support.

Play with keyboard and mouse, a controller or a touch screen. Options, on the title screen and in the pause menu,
holds everything: the picture, draw distance, camera, volumes and the controls, where every key, mouse button and controller button
can be changed and the touch buttons moved. Esc pauses. F11 switches full screen.

| Action | Keyboard and mouse | Controller (Xbox names) |
|---|---|---|
| Move | W A S D or arrow keys | Left stick or D-pad |
| Look around | Mouse | Right stick |
| Fire | Left button | Right trigger or A |
| Aim | Right button, held | Left trigger, held |
| Lock on and strafe | Left Shift, held | Right bumper, held |
| Second attack | Q or middle button | X |
| Use, push, pull | E | A |
| Crouch | C or Left Ctrl | B |
| Shield | F | Y |
| Change weapon | Wheel or R, or 1 to 6 for one you carry | Left bumper |
| Confirm, and go on in story text | Space or Enter | A |
| Back | Backspace | Y |
| Inventory | Tab | View |
| Pause | Esc, P | Menu |
| Speed the game up | The key left of 1, held | None until you set one |
| Quick save, quick load | F5, F9 | None until you set one |

On a touch screen a stick appears under the left thumb, a drag anywhere else turns the camera, and the action buttons are
round the right thumb. A tap keeps Aim on until the next tap. Lock On is off at
first and can be added under Options, Controls, Move Touch Buttons.

## Screenshots

![The same frame at the original draw distance and half as far again](docs/media/draw-distance-comparison.png)
*The original draw distance, and half as far again: the end of the street is no longer black. Far, the default, goes further still.*

![Vaughan in the first mission's ruined street at 16:9](docs/media/street.png)
![Vaughan running past storefronts in the first mission](docs/media/run.png)
![The mission briefing: the dropship over the city](docs/media/briefing.png)

## Known problems

In v0.4.1, the current release:

- Nobody has confirmed a full playthrough of this version yet, so something later in the game may still break.
- On the walkway the picture shakes by about a pixel; the original does it too.
- The frame rate can drop near the keycard console.
- The macOS version starts on an Apple silicon Mac, but has not been played there.

Something wrong? Press B in the game, or choose Report a problem in the menu. Write what is wrong and press Save. Then open the folder it
shows and attach `bug-report.zip` to a [new issue](https://github.com/SomeoneIsWorking/psx-c12/issues/new). After a crash, the port
packs such a report by itself at the next start, in the same `bug-reports` folder. Nothing is sent on its own. The zip holds
pictures of the game, the buttons pressed since the start and the memory card, and no copy of the game.

## Thanks

To the players who report problems through RecompLauncher: the new keyboard and mouse controls began with one of theirs.

## For developers

The port is C++ on [psxport](https://github.com/SomeoneIsWorking/psxport). [docs/development.md](docs/development.md)
says how to build it, how it works and where everything is.

## Credits

Button pictures by Kenney (www.kenney.nl). Button Icons and Controls by Zacksly (CC BY 3.0, https://zacksly.itch.io), made into a font.

## Legal

The code's licence is in [LICENSE](LICENSE).

This is a fan project, not affiliated with or endorsed by the owners of the game, who hold all rights to it.

Built with AI assistance (Claude and other LLMs).
