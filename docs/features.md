# Features — C-12: Final Resistance

Title hops only. Each row is where C-12 joins a psxport feature hop (`psxport F-X.n`, psxport
`docs/features.md`); a feature with no row runs on the framework alone.

## F-BOOT

| hop | joins | owner |
|---|---|---|
| 1 | psxport F-BOOT.1 | `game/entry/catalog.cpp:createCatalog` — the `TitleIdentity` from `title.json` and a `c12::Runtime` |
| 2 | psxport F-BOOT.6 | `game/runtime/runtime.cpp:c12::Runtime::registerOverrides` — binds `StockVSync` and `GuestInterruptLibcd`, installs the four natives below |
| 3 | psxport F-BOOT.6 | `game/runtime/session.cpp:c12::Session` — per-Core `WorldVisibility` |

## F-TURN

| hop | joins | owner |
|---|---|---|
| 1 | psxport F-TURN.2 | `game/frame/frame_driver.cpp:c12::FrameDriver::stepFrame` — logic frame, one turn of `ExecutionBudget::currentTurn` (one field), one commit, audio |
| 2 | psxport F-TURN.2 | `game/frame/vsync_continuation.cpp:resumeVsyncContinuation` — resumes at `r31` after VSync, or ends the run |
| 3 | psxport F-TURN.4 | `game/runtime/runtime.cpp:c12::Runtime::reportRun` — fields and VSync boundaries |

## F-CD

| hop | joins | owner |
|---|---|---|
| 1 | psxport F-CD.1 | `game/runtime/runtime.cpp:c12::Runtime` — stock `CD_cw` at `0x800B4CA8`, work area `0x800EEED0`/`D4`, ready slot `0x800EEEBC` delivered by the guest's INT1 |
| 2 | psxport F-CD.1 | `game/cd/cd_command_completion.cpp:completeCdReadySyncCommand` — runs `CdReadySync` (`0x800ABD98`), then the command-status callback at `0x800EEEB8` |
| 3 | psxport F-CD.3 | `game/runtime/runtime.cpp:c12::Runtime::guestCodeModuleWindow` — the module arena `0x80105E40..0x801FFFF0` (`RELOCS/GT.LVB`) |

## F-RENDER

| hop | joins | owner |
|---|---|---|
| 1 | psxport F-RENDER.2 | `game/runtime/runtime.cpp:c12::Runtime::packetPool` — one window `0x800E3DE4..0x801B0F9C` |
| 2 | psxport F-RENDER.3 | `game/render/world_depth.cpp:installWorldDepth` — terrain and model polygons marked for the depth test |

## F-WIDE

| hop | joins | owner |
|---|---|---|
| 1 | psxport F-WIDE.1 | `game/widescreen/widescreen_policy.cpp:WidescreenPolicy` — 16:9 when `PSXPORT_C12_WIDESCREEN` is on |
| 2 | psxport F-WIDE.2 | `game/render/view_frustum.cpp:rebuildViewFrustumCorners` — `FUN_800660D8` widened with the canvas |
| 3 | psxport F-WIDE.2 | `game/render/world_mesh_pass.cpp:drawWorldMeshPass` — `FUN_8006769C` screen reject widened by the margin |
| 4 | psxport F-WIDE.2 | `game/render/cell_collector.cpp:collectVisibleCells` — `FUN_800684C0` cell box test widened with the frustum |
| 5 | psxport F-WIDE.2 | `game/render/bounds_screen_test.cpp:boxScreenTest`, `sphereScreenTest` — object, actor and effect culls widened by the margin |
| 6 | psxport F-WIDE.2 | `game/render/hanging_cable.cpp:drawCable` — the mission module's cable pieces culled at the widened edges |
| 7 | psxport F-WIDE.2 | `game/render/static_screen.cpp:staticDraw` — the GAME OVER static repeated beside the 4:3 centre |
| 8 | psxport F-WIDE.2 | `game/render/hud_anchor.cpp:installHudAnchor` — the gauges, the weapon, the timer and the visor's panel at the wide picture's sides |

## C12-DRAW (title only)

| hop | owner |
|---|---|
| 1 | `game/title/enhancements.cpp:titleIntSettings` — the `PSXPORT_C12_VIEW_DISTANCE` menu row |
| 2 | psxport `runtime/psx/game/draw_distance.h:DrawDistance` — the one percent-to-scale rule |
| 3 | `game/render/cell_collector.cpp:collectVisibleCells` — `FUN_800684C0`, retail buffer plus the host list |
| 4 | `game/render/world_mesh_pass.cpp:drawWorldMeshPass` — draws the host list with the scaled far clip |
| 5 | `game/render/fog_table.cpp:FogTables` — fade tables stretched by the same scale |
| 6 | `game/render/camera_depth.cpp:bind` — the main camera's first bind after a submit gives it a longer table at its own shift in the title data window, so models, effects and sprites sort and cull out to the stretched far |
| 7 | `game/render/camera_depth.cpp:swapAndSubmit`, `spliceLongTable` — the long table spliced into the camera's own table before DrawOTag (and in each draw replay, `game/replay/draw_section.cpp`); `effectDraw` keeps range-sized effects at their retail size |
| 8 | `game/render/camera_depth.cpp:setFogNearFar` — the GTE depth cue models and effects fade by, stretched by the same scale |

## C12-SKIP (title only)

| hop | owner |
|---|---|
| 1 | `game/frame/frame_driver.cpp:c12::FrameDriver::stepFrame` — `PublisherCardSkip::apply` at each frame start |
| 2 | `game/frontend/publisher_card_skip.cpp:PublisherCardSkip::apply` — Start/Cross ends the publisher card |
| 3 | `game/cinema/cinema_skip.cpp:CinemaSkip::afterScan` — after `Pad_Scan`, Start bound to `Cinema_Update`'s skip action while it is down in a cinema |

## C12-STICK-CAMERA (title only)

| hop | owner |
|---|---|
| 1 | `game/title/enhancements.cpp:rightStickCameraOn` — the knob |
| 2 | `game/runtime/runtime.cpp:Runtime::analogPad` — with the knob the pad answers as an analog DualShock (psxport `Sio0`), so `Pad_Scan` fills both guest sticks |
| 3 | `game/camera/stick_camera.cpp:StickCamera::manualInputOverride` — around the guest `Camera_ManualInput`: the guest's stick is given the player's look (psxport `Pad::cameraStick`'s settings: right looks right, up looks up, unless inverted), R3 as the controller's "behind the target" mode request |
| 4 | psxport F-INPUT mouse look (plan 0241): `StickCamera` `turnByMouse` adds `Pad::mouseLook` to the manual targets; `VisorAim::update` to the visor's angles, `updateGun` to a mounted gun's |
| 5 | guest `Camera_FollowAngles` (`0x80018124`) takes the targets; `CameraMotion` blends the camera matrix for the in-betweens |

## C12-SHOOTER (title only)

| hop | owner |
|---|---|
| 1 | `game/title/enhancements.cpp:shooterModeOn` — the knob; `Runtime::analogPad` answers analog with it |
| 2 | `game/runtime/pad_scan.cpp` → `ShooterMode::afterScan` — once a tick after `Pad_Scan`: `VisorKey` splits R2 into aim and visor, the mode takes or leaves the controls, `LookInput` turns the view and `g_MoveYaw` follows it |
| 3 | `game/camera/stick_camera.cpp` → `ShooterMode::leadCamera` — where the zone leaves the angles to the stick, the guest's camera gets the mode's and hands over without a cut; where a zone fixes them, the mode cuts in and out |
| 4 | `ShooterMode::targetingOverride` (`Targeting_Update`) → `ShooterAim::target`; `playerMoveOverride` (`Player_Move`) → `ShooterWalk::move`; `weaponPlaceOverride`, `fireBeamOverride`, `targetOverride` send the shots to the crosshair |
| 5 | `ShooterMode::collectCellsOverride` (`View_CollectCells`, after the objects moved) → `ShoulderCamera::place`, then `ShooterAim::look` for the next tick, `NearFade::update`, and the light of Vaughan's implant (`Player_UpdateSight`) with the new point |
| 6 | `ShooterMode::hudDrawOverride` (`Hud_Draw`) → `TargetMarks` — the crosshair, target marks and readout; `CameraMotion` turns the in-betweens about `ShooterMode::pivot` |

## F-SAVE

| hop | joins | owner |
|---|---|---|
| 1 | psxport F-SAVE.4 | `game/runtime/runtime.cpp:c12::Runtime::autosaves` — the menu's backup rows; `StageAutosave::registerOverrides` makes `Game::cardAutosave` host-only |
| 2 | | `game/frame/frame_driver.cpp:c12::FrameDriver::stepFrame` — `StageAutosave::frameStart` at each frame start: the prompt override follows `PSXPORT_C12_AUTOSAVE`, the front end's CONTINUE |
| 3 | psxport F-SAVE.4 | `game/save/stage_autosave.cpp:StageAutosave::savePrompt` — `Mission_SavePrompt` (`0x8005D438`): `Save_BuildImage` into its own context, the image `keptBytes` with the icon, no prompt |
| 4 | psxport F-SAVE.4 | `game/save/stage_autosave.cpp:StageAutosave::cardSyncResult` — `Card_SyncResult` (`0x8005AEA4`): a finished card write of the player's save kept without the icon |
| 5 | | `game/save/stage_autosave.cpp:StageAutosave::offerContinue` / `continueNewest` — CONTINUE first and selected in the title menu while a copy passes its checksums; it puts the copy's state at `0x800F5EA0` and leaves the front end as the card load does (scene state 7) |
