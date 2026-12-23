# C-12: Final Resistance Revamped

Play *C-12: Final Resistance* on your PC, from your own PlayStation disc.

![The same frame at the original 4:3 and at 16:9, which shows more of the street](docs/media/widescreen-comparison.png)
*The original 4:3 and 16:9: the wider view shows more of the street.*

## What the port adds

- **Widescreen.** The view is wider and shows more of the level. Nothing is stretched.
- **60 fps.** The original runs at 30; the frames in between are drawn from the game's own movement.
- **See further.** The street and its buildings are drawn 50% further away, adjustable in the menu.
- **Right-stick camera.**
- **Sharper picture.** 3D is drawn at up to 8 times the original resolution.
- **Autosave and Continue.** Where the original stops between chapters to ask about saving, the game saves by itself.
  It also saves when you walk up to a save point. The title menu starts with Continue.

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

Play with a controller or the keyboard. Esc opens the port's own menu, with the picture settings and the options
above; F11 switches full screen.

| PlayStation button | Key |
|---|---|
| D-pad | Arrow keys or W A S D |
| Cross, Circle, Square, Triangle | K, L, J, I |
| L1, R1, L2, R2 | Q, E, 1, 3 |
| Start, Select | Enter, Right Shift or Tab |

## Screenshots

![The same frame at the original draw distance and at +50%](docs/media/draw-distance-comparison.png)
*The original draw distance and +50%: the far end of the street is no longer black.*

![Vaughan in the first mission's ruined street at 16:9](docs/media/street.png)
![Vaughan running past storefronts in the first mission](docs/media/run.png)
![The mission briefing: the dropship over the city](docs/media/briefing.png)

## Known problems

In v0.3.0, the current release:

- Nobody has confirmed a full playthrough of this version yet, so something later in the game may still break.
- On the walkway the picture shakes by about a pixel, and the player and his shadow can flicker.
- The road can wobble, indoor wall pieces can come and go, and a panel behind the truck may flicker.
- The frame rate can drop near the keycard console.
- The macOS version starts on an Apple silicon Mac, but has not been played there.

Press B in the game to save a report of what went wrong, or [open an
issue](https://github.com/SomeoneIsWorking/psx-c12/issues).

## For developers

The port is C++ on [psxport](https://github.com/SomeoneIsWorking/psxport). [docs/development.md](docs/development.md)
says how to build it, how it works and where everything is.

## Legal

The code's licence is in [LICENSE](LICENSE).

This is a fan project, not affiliated with or endorsed by the owners of the game, who hold all rights to it.

Built with AI assistance (Claude and other LLMs).
