# Configuration

C-12's own knobs. Each is a psxport CVar (`runtime/psx/config`): launch environment overrides the saved
settings file, which overrides the default, and `enh()`/`enh_int()` read 0/off in a comparison run
(`PSXPORT_DIAGNOSTIC_RUN`), so a recordcheck or oracle run never sees an enhancement. Framework knobs are
in `external/psxport/docs/config.md`.

| Variable | Default | Meaning |
| --- | --- | --- |
| `PSXPORT_C12_WIDESCREEN` | on | A 16:9 canvas that shows more world, not a stretch (`c12::WidescreenPolicy`). Persistable. |
| `PSXPORT_C12_VIEW_DISTANCE` | 1 | How far the world and its fog are drawn: 0 Vanilla, the original distance; 1 Far, twice it; 2 Farthest, four times it, where the first mission's street ends. Persistable, menu Gameplay page. |
| `PSXPORT_C12_AUTOSAVE` | on | The chapter save prompt saves without asking, into the autosave copies (`c12::StageAutosave`); off shows the retail prompt. The player's card saves are kept as copies and CONTINUE loads the newest either way. Persistable. |
| `PSXPORT_C12_RIGHT_STICK_CAMERA` | on | The pad answers as an analog DualShock, so retail's own stick code runs: the right stick orbits the follow camera (stick up looks up) and the left stick moves by how far it is pushed; R3 puts the camera behind Vaughan (`c12::StickCamera`). Off is the digital pad, the left stick as the d-pad. Persistable, menu Gameplay page. |
| `PSXPORT_C12_SHOOTER_MODE` | off | The third-person shooter mode (`c12::ShooterMode`, plan 0009): camera over the shoulder, crosshair, movement and shots where the view points. The pad answers as an analog DualShock with it, whatever the right-stick setting says. Persistable, menu Gameplay page. |
| `PSXPORT_C12_CLEAR_VISOR` | off | The visor without its frame, green tint, scan lines and black bars (`c12::VisorFrame`, plan 0033); its cross, marks and readout stay. A mounted gun keeps its own frame. Persistable, menu Gameplay page. |
| `PSXPORT_C12_MUSIC`, `_SPEECH`, `_EFFECTS` | 70, 65, 55 | The game's volumes in percent, in steps of 5. The settings win over what a save holds. Persistable, menu Sound page. |
| `PSXPORT_C12_SPEAKERS` | 0 | 0 stereo, 1 mono. Persistable, menu Sound page. |
| `PSXPORT_C12_BRIGHTNESS` | 0 | The game's own brightness, -6..10: how soon the distance goes dark. Persistable, menu Picture page. |

## Draw distance

`psx::game::DrawDistance` (psxport `runtime/psx/game/draw_distance.h`, read through `c12::currentDrawDistance`) is the one place the percentage turns into a scale
factor, `retail * (100 + percent) / 100`. Everything the world pass culls or fades by scales through it:

- the view frustum footprint the visible-cell collector walks (`game/render/cell_collector.cpp`), and the
  ground distance limit at `0x800F0838`;
- the terrain pass's far clip, the fog far word at `0x800F9238` (`game/render/world_mesh_pass.cpp`);
- the fade tables (`game/render/fog_table.cpp`), stretched so the whole ramp moves out in proportion.

The player picks one of three names (`PSXPORT_C12_VIEW_DISTANCE`): a percentage did not say of what. It applies on the next frame.

At 0 the collector and the terrain pass produce the retail buffers, and nothing else changes.

Above 0 the collector first collects the grown footprint into a host list ordered nearest first, then runs
the retail pass, so the guest's 150-cell buffer, its pointer list, the visible flags and the GTE state are
exactly the retail result for every other guest reader. The terrain pass draws the host list instead of the
guest buffer and keeps its visited-polygon list host side. The guest's packet pool is still fixed
(`kPacketPoolWindows`): when a frame draws more than it holds, the pass stops, and because the list is
nearest first the farthest terrain is the part dropped.

The default is 50: half again the retail distance, which costs about 30 percent more frame time in the
first-mission street (harness fields/s from field 1900: 0 27.2, 25 24.6, 50 21.0, 100 14.0, 300 13.1). 100 and
up roughly double the frame time there, because the extra terrain is drawn by the guest's own GPU stream.
