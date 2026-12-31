# Codemap — C-12: Final Resistance

Where C-12's code lives and what each owner owns. Feature chains are in `docs/features.md`; the
framework side is `external/psxport/docs/codemap.md`.

Frame loop: owned. Each step begins the logic frame, resumes the guest's update and draw to its next VSync `0x800A1758` and delivers the fields that wait spans (`Timing::takeStepFields`; `Game_FrameLoop` asks for 2). The body stays guest code because it waits inside itself (`StreamQueue_Drain`, issue 0008).

## Owners

| owner | path | owns |
|---|---|---|
| `createCatalog` | `game/entry/catalog.*` | The one-title catalog: `TitleIdentity` from `title.json` and a `c12::Runtime` |
| `c12::Runtime` | `game/runtime/runtime.*` | The `GameRuntime`: stock VSync and libcd objects bound in `registerOverrides`, the native overrides, session, frame driver, module window, packet pool, Record path, run report |
| `c12::Session`, `worldVisibility`, `drawReplay`, `cinemaSkip` | `game/runtime/session.*` | Per-Core title state: the extended cell list the collector last published, the draw replay |
| `keyLayout`, `touchLayout` | `game/runtime/controls.*` | The actions with their keys, controller buttons and touch buttons (`docs/controls.md`) |
| `WeaponChoice` | `game/runtime/weapon_choice.*` | A weapon picked by number or by turning the wheel back, through `Weapon_Select` |
| `c12::FrameDriver` | `game/frame/frame_driver.*` | One logic frame: one guest turn to the VSync, one commit of its fields, audio per field |
| `resumeVsyncContinuation` | `game/frame/vsync_continuation.*` | Resuming at a VSync continuation in `r31`, or refusing it |
| `DebugMenu` | `game/debug/debug_menu.*` | The Debug tab and `warp <mission>`, over the missions a new game plays; `weapons` gives all six with ammunition, `die` ends the player |
| `MissionWarp` | `game/debug/mission_warp.*` | The mission warp: the guest's next-mission request with a chosen mission, applied at a frame start; `section <n>` goes to another section of the mission through one of its exits |
| `PublisherCardSkip` | `game/frontend/publisher_card_skip.*` | Start/Cross ends the front end's publisher card from its first frame |
| `OptionsMenu`, `assets/menu` | `game/frontend/options_menu.*` | OPTIONS on the title's menu and in the pause menu (`Pause_Cursor` `0x80051A74`) opens the port's menu, in the look of the game's pause menu |
| `followGameOptions` | `game/title/game_options.*` | The game's volumes, speakers and brightness, kept in the settings file |
| `TextSlot` | `game/frontend/text_slot.*` | A text table slot lent to a label of the port's |
| `StageAutosave` | `game/save/stage_autosave.*` | The chapter save prompt (`Mission_SavePrompt` `0x8005D438`) as an autosave into psxport `CardAutosave` host copies, the player's card writes kept too (`Card_SyncResult` `0x8005AEA4`), and the title menu's CONTINUE on the newest copy; a save terminal the player walks up to (`SaveTerminal_Update` `0x8009A684`) saves by itself |
| `SaveList`, `save_file` | `game/save/save_list.*`, `save_file.*` | One list of saves in place of the card screens (`SaveScreen_Update` `0x80059BD0`): newest first, autosaves marked; the save file's checks, place name, build and restore |
| `StickCamera` | `game/camera/stick_camera.*` | Around `Camera_ManualInput` (`0x80015BB0`), which orbits from the analog pad's right stick (`Runtime::analogPad`): the stick's sense (right looks right, up looks up; psxport `camera_stick.*` holds the player's inversion) and the R3 recentre; the mouse on the same orbit |
| `VisorAim` | `game/camera/visor_aim.*` | `VisorAim_Update` (`0x800364A8`) while the visor is worn: the view turns by the mouse, by the stick's deflection, or by a held d-pad direction that gathers speed; on a mounted gun the mouse and the right stick turn its angles before the guest's own update; otherwise the guest's own, both under `RetailDepthRange` |
| `CinemaSkip` | `game/cinema/cinema_skip.*` | After `Pad_Scan` (`0x80043DEC`, wrapped by `runtime/pad_scan.*`): Start bound to the cinema skip action while a cinema runs, so `Cinema_Update` takes its own skip on Start |
| `ShooterMode` | `game/shooter/shooter_mode.*` | The third-person shooter mode (plan 0009): who has the camera and controls each tick, the hand-overs, and every guest function it stands in for |
| `ShoulderCamera` | `game/shooter/shoulder_camera.*` | Its camera on psxport's `shoulder/` (`ShoulderRig` stands it clear of walls, `ShoulderLook` is stick and mouse as one look): framing, easing and shake; written after the objects have moved, before `View_CollectCells` |
| `ShooterAim` | `game/shooter/shooter_aim.*` | What the crosshair meets (`guest_trace.*`, the game's own shot rays), the `Targeting` record from it, and the weapon turned to it |
| `TargetMarks` | `game/shooter/target_marks.*` | The visor's cross, target marks and readout over the shoulder (plan 0034): the game's HUD element 15, looking from past Vaughan |
| `NearFade` | `game/shooter/near_fade.*` | Characters the camera comes too near to thin out (psxport `DepthTest::fadeModel`; `world_depth.*` names the model) |
| `ShooterWalk` | `game/shooter/shooter_walk.*` | Movement relative to the view, through the guest's lock-on strafe |
| `VisorKey` | `game/shooter/visor_key.*` | The visor's own button while R2 aims |
| - | `game/camera/view_matrix.*`, `steady_place.*` | Yaw and pitch as a guest camera MATRIX and back; a camera's place in whole units that keeps its look-at still |
| `completeCdReadySyncCommand` | `game/cd/cd_command_completion.*` | `CdReadySync` (`0x800ABD98`) and the command-status completion it owes |
| `rebuildViewFrustumCorners` | `game/render/view_frustum.*` | `FUN_800660D8`, widened with the canvas |
| `collectVisibleCells`, `CellCollector` | `game/render/cell_collector.*` | `FUN_800684C0`: the retail cell buffer and the extended host list, the cell box test widened with the frustum |
| `CellOutput`, `WorldVisibility` | `game/render/cell_output.*` | Guest and host cell outputs; the published list, nearest first |
| `boxScreenTest`, `sphereScreenTest` | `game/render/bounds_screen_test.*` | `0x800A9E78`/`0x800AA130`: the bounding-volume screen tests every object, actor and effect is culled by, widened by the canvas margin |
| `drawWorldMeshPass` | `game/render/world_mesh_pass.*` | `FUN_8006769C`: terrain polygons, the widened screen reject, the extended far clip |
| `installFloorProbe` | `game/collision/floor_probe.*` | The height a floor made of an object's box answers (`Bounds_BoxRay` `0x800BA974`), exact for a vertical ray |
| `installWorldDepth` | `game/render/world_depth.*` | The depth test between the terrain pass's polygons and the models' (`Model_DrawFaces` `0x800B9AD4`) |
| `HangingCable` | `game/render/hanging_cable.*` | `Cable_Draw`, found in the resident mission module by its opening words: the cable's pieces culled at the widened picture's edges |
| `installStaticScreen` | `game/render/static_screen.*` | `Static_Draw` (`0x8008186C`): the GAME OVER static over the widened picture |
| `FogTables` | `game/render/fog_table.*` | The fade tables, stretched by the draw distance scale |
| `FarPackets` | `game/render/far_packets.*` | Terrain packets past the packet pool's room, kept on the host by table entry until the long table is spliced (issue 0028) |
| `installCameraDepthOverrides`, `spliceLongTable`, `orderingTableRoot` | `game/render/camera_depth.*` | The main camera's longer ordering table at its own shift in the title data window (binders, `Gfx_SwapAndSubmit`, `Camera_ClearTables`, `Effect_Draw`) and its GTE depth cue, grown with the draw distance, so models and effects reach the stretched far and sort as retail does; `RetailDepthRange` for game logic that reads the range; `LongTableContinuity` rebuilds the table after a state load |
| `VisorFrame` | `game/render/visor_frame.*` | `Visor_Draw` (`0x80090214`): the visor's rounded frame lines, and a mounted gun's (`MountedGun_DrawFrame`, `0x8008FAD4`), moved to the drawn picture's edges, again for each in-between; draws no visor frame with the clear visor on |
| `installHudAnchor` | `game/render/hud_anchor.*` | The HUD elements at the sides of the 512-column picture (`Hud_Draw*`, `Visor_DrawTargetPanel`) moved to the drawn picture's edges |
| `PromptIcons` | `game/render/prompt_icons.*` | The pad buttons in the game's texts and prompts, drawn as the key or button the player has set |
| `DrawReplay` | `game/replay/draw_replay.*` | The 60 fps in-betweens: samples at `Game_Draw` (`0x80038440`) and replays it per in-between, without the sound pitch objects set while drawn |
| `DrawSection` | `game/replay/draw_section.*` | `Game_Draw` as psxport's `ReplaySection`: its run and the main camera's ordering table |
| `CameraMotion` | `game/replay/camera_motion.*` | The main camera's source MATRIX (camera + 0x80), blended round its look-at; its cuts from `Camera_Snap` and `Camera_PlaceAround` |
| `ObjectMotion` | `game/replay/object_motion.*` | Each object's MATRIX and its skeleton's animation clocks, paired by record, class and skeleton |
| `MatrixSample` | `game/replay/matrix_sample.*` | One guest MATRIX sampled and written blended by psxport's `TransformRule` |
| `widenedHalfWidth`, `widenedWindowMargin` | `game/widescreen/canvas_widening.*` | The one widening rule: a retail half width scaled by presentation/native width |
| `WidescreenPolicy` | `game/widescreen/widescreen_policy.*` | The title's `GuestWidescreenProjection`: 16:9 when the knob is on |
| `widescreenCvar`, `currentDrawDistance`, `applyPictureDefaults`, `titleIntSettings` | `game/title/enhancements.*` | The title's `pc_enh` knobs and its settings-menu row (`docs/config.md`) |
| measured addresses | `game/facts/title_facts.h` | The port's names for the guest addresses and structure offsets its code reads, taken from the headers `symbol-constants` generates from the decomp's maps (`exe::`, `scratchpad::`), and the values that are the port's own |
| executable identity | `game/facts/executable_identity.h.in` | Generated from `title.json` |
| launcher | `bootstrap.py`, `tools/run.py`, `tools/config.py`, `tools/title_identity.py` | The `external/psxport` fetch, disc resolution, extraction, authentication and build for the zero-argument launch, on psxport `tools/port/launcher.py` |
| replays | `replays/first-mission/` | Boot to the first mission and a run right then left (`PSXPORT_PAD_REPLAY`) |

## Where new work goes

- A guest function C-12 replaces → `game/<subsystem>/`, installed from `c12::Runtime::registerOverrides`.
- Per-Core title state → `c12::Session`.
- A measured guest address → its name in `external/c12-decomp/config/symbols/scus_946.66.txt` and its evidence in
  `external/c12-decomp/docs/re-frontier.md` (a decomp commit first), a structure's field in
  `external/c12-decomp/config/layouts/`, then a use of the generated name in `game/facts/title_facts.h`.
- A title knob → `game/title/enhancements.*` and `docs/config.md`.
- Anything every title shares → psxport, not here.
