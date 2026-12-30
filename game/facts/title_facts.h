// title_facts.h — the port's names for what C-12's own code reads: addresses and offsets come from the decomp's maps,
// the values here are its own; evidence in c12-decomp docs/re-frontier.md.

#pragma once

#include "guest_address_range.h"
#include "guest_packet_pool_windows.h"
#include "scratchpad_symbols.hpp"
#include "scus_946_66_symbols.hpp"

#include <cstdint>

namespace c12 {

// The executable's names, structures and scratchpad words, generated from external/c12-decomp's maps.
namespace exe = symbols::scus_946_66;
namespace scratchpad = symbols::scratchpad;

// libetc VSync entry and vs-count, libcd CD command entry, title's CdReadySync wrapper.
inline constexpr std::uint32_t kVSyncAddress = exe::VSync;
inline constexpr std::uint32_t kVSyncQueryCounterAddress = exe::Vs_count;
inline constexpr std::uint32_t kCdCommandAddress = exe::CD_cw;
inline constexpr std::uint32_t kCdReadySyncAddress = exe::CdReadySync;

// libcd CdRead(sectors, buf, mode) and CdReadSync(mode, result); the loader FUN_800abce4 blocks on both.
inline constexpr std::uint32_t kCdReadAddress = exe::CdRead;
inline constexpr std::uint32_t kCdReadSyncAddress = exe::CdReadSync;

// libcd work area written by CdLastPos: position, then mode.
inline constexpr std::uint32_t kCdLastPositionAddress = exe::CD_lastpos;
inline constexpr std::uint32_t kCdLastModeAddress = exe::CD_lastmode;

// libcd CdReadyCallback slot and data-ready status.
inline constexpr std::uint32_t kCdReadyCallbackSlotAddress = exe::CD_cbready;
// DMACallback's table, a word a channel. The speech stream's end marks are handled in channel 3's (0x80057EC0), the
// sound uploads' ends in channel 4's.
inline constexpr std::uint32_t kDmaCallbackTableAddress = exe::g_DMACallbacks;
inline constexpr std::uint8_t kCdReadyStatus = 1u;

// Command-status callback slot; the guest installs FUN_80057f7c, which sets 0x800F0778 and decrements 0x800F0758.
inline constexpr std::uint32_t kCdCommandStatusCallbackSlotAddress = exe::CD_cbsync;

// InitHeap base to stack base; the loader places relocatable modules here (GT.LVB at 0x8011F9BC).
inline constexpr GuestAddressRange kGuestCodeModuleWindow = {0x00105E40u, 0x001FFFF0u};

// One window holding both parity OTs (0x801AFF98, 0x801B0F98) and their nodes from 0x800E3DE4.
inline constexpr std::uint32_t kPacketPoolLow = 0x800E3DE4u;
inline constexpr std::uint32_t kPacketPoolHigh = 0x801B0F9Cu;
inline constexpr psx::gpu::GuestPacketPoolWindows kPacketPoolWindows{
    .representation = psx::gpu::GuestPacketPoolWindows::Representation::SingleWindow,
    .base = kPacketPoolLow,
    .end = kPacketPoolHigh,
};

// The scene loop (0x8003736C): its state (3 while a mission runs), the leave request the gameplay loop ends on (5 loads
// the mission at the index), the mission index and its section; the gameplay loop's VSync(2) returns to
// kFrameLoopVSyncReturn.
inline constexpr std::uint32_t kSceneStateAddress = exe::g_SceneState;
inline constexpr std::uint32_t kSceneStateRunning = 3u;
inline constexpr std::uint32_t kSceneStateLoads = 2u;
inline constexpr std::uint32_t kLeaveRequestAddress = exe::g_LeaveRequest;
inline constexpr std::uint32_t kLeaveNextMission = 5u;
inline constexpr std::uint32_t kMissionIndexAddress = exe::g_MissionIndex;
inline constexpr std::uint32_t kMissionSectionAddress = exe::g_MissionSection;
inline constexpr std::uint32_t kFrameLoopVSyncReturn = exe::Game_FrameLoopVSyncReturn;
// The front end (scene state 6) runs the module whose buffer the slot gp+0x29C holds (RELOCS/GT.LVB); offsets are
// from that buffer: its frame's VSync(2) return, its state word (1 the publisher card) and the card's frame count,
// which lets buttons end the card only below kFrontEndCardButtonsFrom.
inline constexpr std::uint32_t kSceneStateFrontEnd = 6u;
inline constexpr std::uint32_t kModuleSlotAddress = exe::g_ModuleSlot;
// A module buffer starts with its section count and one {offset, code bytes, relocations} per section.
inline constexpr std::uint32_t kModuleCodeBytes = 0x8u;
inline constexpr std::uint32_t kModuleHeaderBytes = 0x20u;
inline constexpr std::uint32_t kFrontEndFrameVSyncReturn = 0x1848u;
inline constexpr std::uint32_t kFrontEndState = 0x35E4u;
inline constexpr std::uint32_t kFrontEndStateCard = 1u;
inline constexpr std::uint32_t kFrontEndCardHold = 0x3628u;
inline constexpr std::uint32_t kFrontEndCardButtonsFrom = 0x96u;
// The buttons pressed this frame (gp+0xA54, the pad scan's edges) and Start/Cross, the title's confirm.
inline constexpr std::uint32_t kPressedButtonsAddress = exe::g_PressedButtons;
inline constexpr std::uint32_t kHeldButtonsAddress = exe::g_HeldButtons; // gp+0xA50
inline constexpr std::uint32_t kPressedUp = 0x4u;
inline constexpr std::uint32_t kPressedDown = 0x8u;
inline constexpr std::uint32_t kPressedBack = 0x10u;
inline constexpr std::uint32_t kPressedAccept = 0x20u;
inline constexpr std::uint32_t kConfirmButtons = 0x1020u;

// Pad_Scan, the active cinema (gp+0xA70, 0 when none) and the control table (gp+0x154): a pointer per action to its
// button record, Pause at +0x20 and the cinema skip at +0x28. A record's flags (u16) have bit 1 while the button is
// down.
inline constexpr std::uint32_t kPadScanAddress = exe::Pad_Scan;
inline constexpr std::uint32_t kActiveCinemaAddress = exe::g_ActiveCinema;
inline constexpr std::uint32_t kControlTableAddress = exe::g_ControlTablePtr;
inline constexpr std::uint32_t kControlPauseAction = exe::ControlTable_pause;
inline constexpr std::uint32_t kControlSkipAction = exe::ControlTable_skip;
inline constexpr std::uint32_t kButtonFlags = exe::Button_flags;
// Its owner (u32) is the reader that took the press, 0 when none has.
inline constexpr std::uint32_t kButtonTaken = exe::Button_takenBy;
inline constexpr std::uint16_t kButtonDown = 0x2u;

// Camera_ManualInput (once a tick from Camera_Update, with the camera controller in a0) reads g_PadRightStick's x
// and y (0x800F1B78 + 8 and + 0xA, -128..127, +y down), which Pad_Scan fills while the pad is analog. The controller's
// one-shot mode request (+0x3A, u16) runs mode 1 of Camera_Mode's table (0x800C80BC) the next tick its manual targets
// are unset: the manual yaw target from its target's yaw (*(+0x48) + 2). R3's bit in the scan's pressed word, which no
// action reads. Evidence in c12-decomp docs/re-frontier.md (camera.manual-input).
inline constexpr std::uint32_t kCameraManualInputAddress = exe::Camera_ManualInput;
inline constexpr std::uint32_t kPadRightStickX = exe::g_PadRightStick + 8u;
inline constexpr std::uint32_t kPadRightStickY = exe::g_PadRightStick + 0xAu;
inline constexpr std::uint32_t kCameraModeRequest = exe::CameraController_modeRequest;
inline constexpr std::uint16_t kCameraModeBehindTarget = 1u;
inline constexpr std::uint16_t kRecentreButton = 0x8000u;
// The controller's orbit angles, 4096 a turn, and the manual targets Camera_FollowAngles puts them at the same tick, -1
// for none. The pitch stays within the limits, counted from straight down (-0x400); a larger one lowers the camera. The
// flags (+0x18) mark which target is the player's; bit 2 is cleared with either.
inline constexpr std::uint32_t kCameraOrbitPitch = exe::CameraController_orbitPitch;
inline constexpr std::uint32_t kCameraOrbitYaw = exe::CameraController_orbitYaw;
inline constexpr std::uint32_t kCameraManualPitch = exe::CameraController_manualPitch;
inline constexpr std::uint32_t kCameraManualYaw = exe::CameraController_manualYaw;
inline constexpr std::uint16_t kCameraNoTarget = 0xFFFFu;
inline constexpr std::uint32_t kCameraControllerFlags = exe::CameraController_flags;
inline constexpr std::uint32_t kCameraFlagSettled = 0x4u;
inline constexpr std::uint32_t kCameraFlagManualPitch = 0x800u;
inline constexpr std::uint32_t kCameraFlagManualYaw = 0x1000u;
inline constexpr std::int32_t kCameraPitchFromDown = 0x400;
inline constexpr std::int32_t kCameraPitchLowest = 0x20;
inline constexpr std::int32_t kCameraPitchHighest = 0x7E0;
inline constexpr std::uint32_t kAngleMask = 0xFFFu;

// The level table: one record per mission, its module file name (a string pointer) first and the mission
// Mission_Advance loads next (u16); Mission_Advance wraps past the last. NEW GAME loads kFirstMission; 0 and 1 are
// TI.LVB records that name themselves next.
inline constexpr std::uint32_t kLevelTableAddress = exe::g_LevelTable;
inline constexpr std::uint32_t kLevelRecordStride = exe::LevelRecord_size;
inline constexpr std::uint32_t kLevelModuleName = exe::LevelRecord_moduleName;
inline constexpr std::uint32_t kLevelNextMission = exe::LevelRecord_nextMission;
inline constexpr std::uint32_t kFirstMission = 2u;
inline constexpr std::uint32_t kLevelModuleNameMax = 32u;
inline constexpr std::uint32_t kLastMission = 0x17u;

// A section's exits: g_World names the mission's section count (sections +0x10) and each section's places (places +8,
// {u16 count, records} a section). A place whose flags and effects have the exit bits leads to the place in another
// section with its target as id (11 bits; the section is above them). Section_Leave goes to the place at the player's
// actor + exit.
inline constexpr std::uint32_t kWorldAddress = exe::g_World;
inline constexpr std::uint32_t kWorldSections = exe::World_sections;
inline constexpr std::uint32_t kSectionsCount = 0x10u; // negated
inline constexpr std::uint32_t kWorldPlaces = exe::World_places;
inline constexpr std::uint32_t kPlacesTable = 0x8u;
inline constexpr std::uint32_t kPlaceStride = exe::Place_size;
inline constexpr std::uint32_t kPlaceId = exe::Place_id;
inline constexpr std::uint32_t kPlaceFlags = exe::Place_flags;
inline constexpr std::uint32_t kPlaceTarget = exe::Place_target;
inline constexpr std::uint32_t kPlaceEffects = exe::Place_effects;
inline constexpr std::uint32_t kPlaceActs = 0x80u;
inline constexpr std::uint32_t kPlaceLeaves = 0x5u;
inline constexpr std::uint32_t kPlaceIdMask = 0x7FFu;
inline constexpr std::uint32_t kActorExit = exe::Actor_exit;
inline constexpr std::uint32_t kSectionLeaveAddress = exe::Section_Leave;

// The gameplay loop's draw section Game_Draw(mode) and its mode word (0 in play, 1 in the pause view).
inline constexpr std::uint32_t kDrawSectionAddress = exe::Game_Draw;
inline constexpr std::uint32_t kGameModeAddress = exe::g_GameMode;
inline constexpr std::uint32_t kGameModePaused = 1u;
// A camera record (the list at gp+0xC90; the main one at gp+0x9E4): its ordering table length (u16), its two tables
// by buffer parity and the one being built, which Gfx_SwapAndSubmit sets after the VSync.
inline constexpr std::uint32_t kCameraTableLength = exe::Camera_tableLength;
inline constexpr std::uint32_t kCameraBuildTable = exe::Camera_buildTable;
// Its table length's log2 and its table shift (u16s), its two tables (+0x74, +0x78 by buffer parity) and the record's
// size before them: the camera allocator lays the two tables inline after the record.
inline constexpr std::uint32_t kCameraTableLog2 = exe::Camera_tableLog2;
inline constexpr std::uint32_t kCameraTableShift = exe::Camera_tableShift;
inline constexpr std::uint32_t kCameraTables = exe::Camera_tables;
inline constexpr std::uint32_t kCameraRecordBytes = exe::Camera_size;
// Its depth range (u16): Camera_SetDepthRange(camera, n) makes it 1 << (15 - n) and the table shift (+0x70) the one
// that spans it with the table, so the range is the length << shift; models cull past the table, effects past the
// range. Its projection distance H (u16) and fog near and far (words) are what the binders pass SetFogNearFar(near,
// far, H), which loads the GTE depth cue unless far - near < 100. Camera_DrawLists and Camera_Apply bind a camera: GTE
// view, depth cue, and the scratchpad drawing camera, shift, length and table that every later draw reads.
inline constexpr std::uint32_t kCameraDepthRange = exe::Camera_depthRange;
inline constexpr std::uint32_t kCameraProjection = exe::Camera_projection;
inline constexpr std::uint32_t kCameraFogNear = exe::Camera_fogNear;
inline constexpr std::uint32_t kCameraFogFar = exe::Camera_fogFar;
inline constexpr std::uint32_t kCameraDrawListsAddress = exe::Camera_DrawLists;
inline constexpr std::uint32_t kCameraApplyAddress = exe::Camera_Apply;
inline constexpr std::uint32_t kSetFogNearFarAddress = exe::SetFogNearFar;
// Gfx_SwapAndSubmit links each camera's two DR_ENV packets (+0x30 and +0x3C, 0x1C apart by buffer parity) into the
// last slot of its build table before DrawOTag, unless flag bit 0 at +8 is set; the parity word is gp+0xCB8.
inline constexpr std::uint32_t kCameraFlags = exe::Camera_flags;
inline constexpr std::uint32_t kCameraDrawEnvironment = exe::Camera_drawEnvironments;
inline constexpr std::uint32_t kCameraDrawEnvironmentPair = 0xCu;
inline constexpr std::uint32_t kCameraDrawEnvironmentStride = 0x1Cu;
inline constexpr std::uint32_t kBufferParityAddress = exe::g_BufferParity;
inline constexpr std::uint32_t kGfxSwapAndSubmitAddress = exe::Gfx_SwapAndSubmit;
// Camera_ClearTables(camera) clears both of a camera's tables to its length (+0x6C), for every camera when the screen
// is reset around a load.
inline constexpr std::uint32_t kCameraClearTablesAddress = exe::Camera_ClearTables;
// The live camera records (gp+0xC90): a ring from this sentinel through each record's first word, which
// Gfx_SwapAndSubmit walks; the main camera pointer (gp+0x9E4) keeps a freed record until the next mission sets it.
inline constexpr std::uint32_t kCameraListAddress = exe::g_CameraList;
// Effect_Draw(effect, camera) culls past the camera's range (+0x72) and links into its build table; with
// kEffectRangeSized in the effect's flags (+0xC) it also scales the effect by that range over its depth, read through
// the drawing camera (kDrawCameraAddress).
inline constexpr std::uint32_t kEffectDrawAddress = exe::Effect_Draw;
inline constexpr std::uint32_t kEffectFlags = exe::Effect_flags;
inline constexpr std::uint32_t kEffectHidden = 0x1u;
inline constexpr std::uint32_t kEffectRangeSized = 0x20u;
inline constexpr std::uint32_t kEffectMatrix = exe::Effect_matrix; // pointer
// Its source transform: a MATRIX of the camera's world rotation and position, which Camera_BuildMatrices makes the
// view.
inline constexpr std::uint32_t kCameraSourceTransform = exe::Camera_source;
// The camera cuts the game declares (c12-decomp docs/frame-loop.md, Camera cuts). Camera_Snap(controller, look-at,
// position, ...) writes a controller's view straight into its rig (controller + 0x40), whose MATRIX at +0xC is the main
// camera's source with the position at +0x20; Camera_SetAttributes snaps on a zone change it does not ease, and
// Camera_PlaceAround (Camera_Update's placement request, a level start) re-places the camera around its target.
// The cinema driver Cinema_ApplyCamera snaps every tick a script keys the camera, so its snap is a shot change only
// when it moves the camera farther than its keyed motion does.
inline constexpr std::uint32_t kCameraSnapAddress = exe::Camera_Snap;
inline constexpr std::uint32_t kCameraPlaceAroundAddress = exe::Camera_PlaceAround;
inline constexpr std::uint32_t kCinemaCameraSnapReturn = exe::Cinema_CameraSnapReturn;
inline constexpr std::uint32_t kCameraControllerRig = exe::CameraController_rig;
inline constexpr std::uint32_t kCameraControllerLookAt = exe::CameraController_lookAt;
inline constexpr std::uint32_t kRigSourceTransform = exe::CameraRig_source;
inline constexpr std::uint32_t kRigPosition = exe::CameraRig_position;
// The controller that wrote the rig this tick; its look-at is three s16.
inline constexpr std::uint32_t kRigController = exe::CameraRig_controller;
// Camera_DrawLists' scratchpad draw state: the table being linked into (its length a u16), and the packet pool's cursor
// and end.
inline constexpr std::uint32_t kDrawTableLengthAddress = scratchpad::g_DrawTableLength;
inline constexpr std::uint32_t kDrawTableAddress = scratchpad::g_DrawTable;
inline constexpr std::uint32_t kPacketCursorAddress = scratchpad::g_PacketCursor;
inline constexpr std::uint32_t kFrameCountAddress = exe::g_FrameCount; // gp+0xCB4, one a frame of the scene loop
inline constexpr std::uint32_t kPacketEndAddress = scratchpad::g_PacketEnd;
// ScreenEffect_Draw runs the active screen effect once a gameplay frame, before Game_Draw. Visor_Draw (effect 2) builds
// the visor's rounded frame first when it fits: a LINE_G2 from x 0 and one from x 512 on each of 176 rows, end to end
// from the cursor. A mounted gun's (effect 1) has 192 such rows, and 23 of them two more lines from the middle.
inline constexpr std::uint32_t kScreenEffectDrawAddress = exe::ScreenEffect_Draw;
inline constexpr std::uint32_t kVisorDrawAddress = exe::Visor_Draw;
inline constexpr std::uint32_t kVisorFrameLines = 2u * 176u;
inline constexpr std::uint32_t kGunFrameDrawAddress = exe::MountedGun_DrawFrame;
inline constexpr std::uint32_t kGunFrameLines = 2u * (192u + 23u);
inline constexpr std::uint32_t kFrameLineBytes = 0x14u;
inline constexpr std::uint32_t kFrameLineX = 0x8u; // its first end
inline constexpr std::uint16_t kFrameRightX = 512u;
// The HUD's side elements (c12-decomp docs/re-frontier.md present.hud): each draws one element into the first slots of
// the HUD camera's table (gp+0xA08) or the main camera's. The visor's target panel puts its text in a camera of its own
// (gp+0xA04), whose drawing area is the panel's inside.
inline constexpr std::uint32_t kHudDrawHealthAddress = exe::Hud_DrawHealth;
inline constexpr std::uint32_t kHudDrawBatteryAddress = exe::Hud_DrawBattery;
inline constexpr std::uint32_t kHudDrawWideGaugeAddress = exe::Hud_DrawWideGauge;
inline constexpr std::uint32_t kHudDrawGaugeAddress = exe::Hud_DrawGauge;
inline constexpr std::uint32_t kHudDrawWeaponAddress = exe::Hud_DrawWeapon;
inline constexpr std::uint32_t kHudDrawTimerAddress = exe::Hud_DrawTimer;
inline constexpr std::uint32_t kHudDrawLogoAddress = exe::Hud_DrawLogo;
inline constexpr std::uint32_t kVisorDrawTargetPanelAddress = exe::Visor_DrawTargetPanel;
// The visor's marks are HUD element 15, which only the visor and a mounted gun open; its target is an object or 0, and
// its panel's height (u16) goes down to 0 without one.
inline constexpr std::uint32_t kVisorDrawTargetsAddress = exe::Visor_DrawTargets;
inline constexpr std::uint32_t kVisorDrawWarningsAddress = exe::Visor_DrawWarnings;
inline constexpr std::uint32_t kVisorTargetAddress = exe::g_VisorTarget;
inline constexpr std::uint32_t kVisorPanelHeightAddress = exe::g_VisorPanelHeight;
inline constexpr std::uint32_t kVisorTargetsElement = 15u;
inline constexpr std::uint32_t kVisorTargetsFlagsAddress =
    exe::g_HudElements + kVisorTargetsElement * exe::HudElement_size + exe::HudElement_flags;
inline constexpr std::uint32_t kHudElementActive = 0x1u;
inline constexpr std::uint32_t kHudElementOpenAddress = exe::HudElement_Open;   // (element)
inline constexpr std::uint32_t kHudElementCloseAddress = exe::HudElement_Close; // (element)
inline constexpr std::uint32_t kHudCameraPointerAddress = exe::g_HudCamera;
inline constexpr std::uint32_t kHudTextCameraPointerAddress = exe::g_HudTextCamera;
// The object list: a head word, records linked by +4 up to the sentinel, each with its class (draw method at
// class + 0x84) and its world MATRIX.
inline constexpr std::uint32_t kObjectListHead = exe::g_ObjectList;
inline constexpr std::uint32_t kObjectListSentinel = exe::g_ObjectListEnd;
inline constexpr std::uint32_t kObjectNext = exe::Object_next;
inline constexpr std::uint32_t kObjectClass = exe::Object_class;
inline constexpr std::uint32_t kObjectTransform = exe::Object_transform;
// A skinned object's skeleton slot (the skeleton's address), its joint count (u16) and its joints, kJointStride
// bytes apart (Skeleton_Translate); each joint's animation clock (a pointer to its time word) and track (Anim_Sample).
inline constexpr std::uint32_t kObjectSkeleton = exe::Object_skeleton;
inline constexpr std::uint32_t kSkeletonJointCount = exe::Skeleton_jointCount;
inline constexpr std::uint32_t kSkeletonJoints = exe::Skeleton_joints;
inline constexpr std::uint32_t kJointStride = exe::Joint_size;
inline constexpr std::uint32_t kJointClock = exe::Joint_clock;
inline constexpr std::uint32_t kJointTrack = exe::Joint_track;

// Bounds screen tests, one per bounding type (the vtables at g_BoundsTypes 0x801030F0, slot +4): the box projects its
// eight corners, the sphere its centre and radius, against the drawing camera's screen size (camera + 0x14 width,
// + 0x16 height) at the GTE's OFX/OFY; 0 culls, 1 straddles an edge, 2 is wholly inside.
inline constexpr std::uint32_t kBoundsBoxScreenTestAddress = exe::Bounds_BoxScreenTest;
inline constexpr std::uint32_t kBoundsSphereScreenTestAddress = exe::Bounds_SphereScreenTest;
// Square root by table (0x800EEB38); the sphere test passes its radius word through it.
inline constexpr std::uint32_t kBoundsRadiusAddress = exe::SquareRoot0;
// Bounds_BoxRay, the table's slot +8 for a box: its whole extents (three u16), its centre (three s16) and a matrix of
// its own (a pointer, 0 when it has none).
inline constexpr std::uint32_t kBoundsBoxRayAddress = exe::Bounds_BoxRay;
inline constexpr std::uint32_t kBoxExtents = exe::BoundsBox_extents;
inline constexpr std::uint32_t kBoxCentre = exe::BoundsBox_centre;
inline constexpr std::uint32_t kBoxMatrix = exe::BoundsBox_matrix;
inline constexpr std::uint32_t kDrawCameraAddress = scratchpad::g_DrawCamera;
inline constexpr std::uint32_t kCameraScreenWidth = exe::Camera_screenWidth;

// World view frustum corner builder, its table (four 8-byte s16 x, y, z entries) and the zone words it reads.
inline constexpr std::uint32_t kViewFrustumBuilderAddress = exe::View_BuildFrustumCorners;
inline constexpr std::uint32_t kViewFrustumCornerTableAddress = exe::g_FrustumCorners;
inline constexpr std::uint32_t kFrustumCornerCount = 4u;
inline constexpr std::uint32_t kFrustumCornerStride = 8u;
// 16.16 words: projection distance H in the high half, frustum reach in the full word.
inline constexpr std::uint32_t kZoneProjectionDistanceAddress = exe::g_ZoneProjectionDistance;
inline constexpr std::uint32_t kZoneFrustumReachAddress = exe::g_ZoneFrustumReach;
// Normalizes the (x, y, z) word triple at a0, writing the result to a1.
inline constexpr std::uint32_t kVectorNormalizeAddress = exe::VectorNormal;

// Model_Draw(instance, camera) and the face loop under it, which projects and stores every model face.
inline constexpr std::uint32_t kModelDrawAddress = exe::Model_Draw;
inline constexpr std::uint32_t kModelFacesAddress = exe::Model_DrawFaces;

// Static_Draw: the GAME OVER static, in the main camera's nearest slot. Its last packet is the subtractive TILE over
// the buffer; below it lie the noise sprites, each 0x18 bytes with a shuffled palette's upload (A0 at +0x1C) behind it.
inline constexpr std::uint32_t kStaticDrawAddress = exe::Static_Draw;
inline constexpr std::uint32_t kStaticTileBytes = 0x14u;
inline constexpr std::uint32_t kStaticSpriteBytes = 0x5Cu;
inline constexpr std::uint32_t kStaticUploadCommand = 0x1Cu;
inline constexpr std::uint32_t kUploadCommand = 0xA0000000u;

// World terrain polygon pass and the guest words it reads; the header is the zone/visibility state block.
inline constexpr std::uint32_t kWorldMeshPassAddress = exe::World_DrawMeshPass;
inline constexpr std::uint32_t kWorldHeaderAddress = exe::g_WorldHeader;
inline constexpr std::uint32_t kWorldAttributeTableAddress = exe::g_WorldAttributeTable;
inline constexpr std::uint32_t kWorldShadeTablesAddress = exe::g_WorldShadeTables;
inline constexpr std::uint32_t kWorldPassSaveAreaAddress = exe::g_WorldPassSave;
// Subdivision tables in the executable's data: midpoint index pairs per shape, packet slot tables per shape and level.
inline constexpr std::uint32_t kQuadMidpointPairsAddress = exe::QuadMidpointPairs;
inline constexpr std::uint32_t kTriMidpointPairsAddress = exe::TriMidpointPairs;
inline constexpr std::uint32_t kQuadCoarseSlotsAddress = exe::QuadCoarseSlots;
inline constexpr std::uint32_t kQuadFineSlotsAddress = exe::QuadFineSlots;
inline constexpr std::uint32_t kTriCoarseSlotsAddress = exe::TriCoarseSlots;
inline constexpr std::uint32_t kTriFineSlotsAddress = exe::TriFineSlots;

// Visible-cell collector (FUN_800684C0) and the guest words and helpers it reads; evidence in docs/re-frontier.md.
inline constexpr std::uint32_t kCellCollectorAddress = exe::World_CollectVisibleCells;
// The game's gp is 0x800EFC10; these are its gp-relative words.
inline constexpr std::uint32_t kWorldLevelPointerAddress = exe::g_WorldLevel;            // gp+0xAA8
inline constexpr std::uint32_t kCameraPointerAddress = exe::g_Camera;                    // gp+0x9E4
inline constexpr std::uint32_t kGroundBandAddress = exe::g_GroundBand;                   // gp+0xC18, s16
inline constexpr std::uint32_t kGroundPlaneLowAddress = exe::g_GroundPlaneLow;           // gp+0xC20
inline constexpr std::uint32_t kGroundPlaneHighAddress = exe::g_GroundPlaneHigh;         // gp+0xC24
inline constexpr std::uint32_t kGroundDistanceLimitAddress = exe::g_GroundDistanceLimit; // gp+0xC28
// Zone flag word at header+4 (1 paged, 2 trim leading polygons, 4 trim trailing) and the projection distance H.
inline constexpr std::uint32_t kWorldHeaderFlagsAddress = kWorldHeaderAddress + 4u;
inline constexpr std::uint32_t kZoneProjectionPlaneAddress = exe::g_ZoneProjectionPlane;
// Zero-terminated list of the cell records the collector flagged; 150 entries plus the terminator fill it.
inline constexpr std::uint32_t kVisibleCellListAddress = exe::g_VisibleCells;
inline constexpr std::uint32_t kRetailCellCapacity = 0x96u;
inline constexpr std::uint32_t kCellGroupStride = 12u;
// Footprint row tables, 64 s16 rows each: first column then last column.
inline constexpr std::uint32_t kFootprintFirstColumnAddress = exe::g_FootprintFirstColumn;
inline constexpr std::uint32_t kFootprintLastColumnAddress = exe::g_FootprintLastColumn;
inline constexpr std::uint32_t kGridDimension = 64u;
// Scaled-identity matrix constant the collector's cell test builds its projection from.
inline constexpr std::uint32_t kCellTestScaleMatrixAddress = exe::g_CellTestScaleMatrix;
// libgte helpers the collector calls: GetRotMatrix, SquareRoot0, the pitch angle, ScaleMatrix, MulMatrix, and the
// footprint edge rasterizer that fills the row tables.
inline constexpr std::uint32_t kReadRotationMatrixAddress = exe::GetRotMatrix;
inline constexpr std::uint32_t kSquareRootAddress = exe::SquareRoot0;
inline constexpr std::uint32_t kPitchAngleAddress = exe::PitchAngle;
inline constexpr std::uint32_t kScaleMatrixAddress = exe::ScaleMatrix;
inline constexpr std::uint32_t kMultiplyMatrixAddress = exe::MulMatrix;
inline constexpr std::uint32_t kFootprintEdgeAddress = exe::World_RasterizeFootprintEdge;
// Fog table source words: near and far (16.16 depths), the start and end intensities and the bias.
inline constexpr std::uint32_t kFogNearAddress = exe::g_FogNear;
inline constexpr std::uint32_t kFogFarAddress = exe::g_FogFar;
inline constexpr std::uint32_t kFogStartAddress = exe::g_FogStart;
inline constexpr std::uint32_t kFogEndAddress = exe::g_FogEnd;
inline constexpr std::uint32_t kFogBiasAddress = exe::g_FogBias;

// Saving (c12-decomp docs/saving.md). Mission_Load runs Mission_SavePrompt(point) before a mission whose level record
// names a save point (+0x3A), unless a load restores it. Save_BuildImage fills the save context's file buffer (+4,
// 0x3980 bytes from Heap_Alloc) with the 0x208-byte card header and the 0x170C-byte game state; Card_SyncResult(func,
// result) takes each finished card call, func 4 the write of the 0x1980-byte file from the write buffer (+8).
inline constexpr std::uint32_t kSavePromptAddress = exe::Mission_SavePrompt;
inline constexpr std::uint32_t kSaveBuildImageAddress = exe::Save_BuildImage;
inline constexpr std::uint32_t kSaveFreeBuffersAddress = exe::SaveFile_FreeBuffers;
inline constexpr std::uint32_t kCardSyncResultAddress = exe::Card_SyncResult;
inline constexpr std::uint32_t kHeapAllocAddress = exe::Heap_Alloc;
inline constexpr std::uint32_t kHeapFreeAddress = exe::Heap_Free;
inline constexpr std::uint32_t kSaveContextNameAddress = exe::g_SaveContextName;
inline constexpr std::uint32_t kSaveContextAddress = exe::g_SaveContext; // gp+0x9D8, 0 while no card screen is open
inline constexpr std::uint32_t kSavePromptActiveAddress = exe::g_SavePromptActive; // gp+0x2AC: a mission-start save
inline constexpr std::uint32_t kSavePromptPointAddress =
    exe::g_SavePromptPoint; // gp+0x2A8: the save point's name index
inline constexpr std::uint32_t kSaveContextBytes = exe::SaveContext_size;
// SaveTerminal_Update, the running object (gp+0x9CC) a terminal: its record names the save point, its state holds the
// trigger's flags and whether the card screen opens this frame. The player is gp+0x9BC. A trigger is offered while it
// is the one the action button would use.
inline constexpr std::uint32_t kSaveTerminalUpdateAddress = exe::SaveTerminal_Update;
inline constexpr std::uint32_t kCurrentObjectAddress = exe::g_CurrentObject;
inline constexpr std::uint32_t kPlayerPointerAddress = exe::g_Player;
inline constexpr std::uint32_t kObjectRecord = exe::Object_record;
inline constexpr std::uint32_t kObjectState = exe::Object_state;
inline constexpr std::uint32_t kTerminalRecordPoint = exe::TerminalRecord_savePoint;
inline constexpr std::uint32_t kTerminalTriggerFlags = exe::TerminalState_triggerFlags;
inline constexpr std::uint32_t kTriggerOffered = 0x200u;
inline constexpr std::uint32_t kTerminalOpens = exe::TerminalState_opens;
inline constexpr std::uint32_t kSaveContextLoads = 0x8u;    // in its first word: opened to load
inline constexpr std::uint32_t kSaveContextLoaded = 0x200u; // there too: SaveScreen_Close goes into the loaded game
inline constexpr std::uint32_t kSaveContextFileBuffer = exe::SaveContext_fileBuffer;
inline constexpr std::uint32_t kSaveContextWriteBuffer = exe::SaveContext_writeBuffer;
inline constexpr std::uint32_t kSaveContextBuffers = 0x14u; // +4 to +0x10: the four buffer words Save_FreeBuffers frees
// The card screen: SaveScreen_Update runs once a frame while its context is there, SaveScreen_Close frees it. The first
// update sets the screen flags' bit 0 and holds the play; the close clears both. gp+0xBA8 takes how it was left.
inline constexpr std::uint32_t kSaveScreenUpdateAddress = exe::SaveScreen_Update;
inline constexpr std::uint32_t kSaveScreenCloseAddress = exe::SaveScreen_Close;
inline constexpr std::uint32_t kScreenFlagsAddress = exe::g_MissionFlags;
inline constexpr std::uint32_t kScreenHoldsPlay = 0x1u;
inline constexpr std::uint32_t kPlayHeldAddress = exe::g_GameMode;
inline constexpr std::uint32_t kScreenResultAddress = exe::g_ScreenResult;
inline constexpr std::uint32_t kScreenLeft = 0x10u;
// Text: Text_Width(string, glyph widths, 0) and Text_Draw(style, string), the style {font, colour, x, y, shadow,
// camera}. The menu font's second word is its glyph table. A prompt is Prompt_Draw(place, text, 0, camera, 0, 0, 0).
inline constexpr std::uint32_t kTextWidthAddress = exe::Text_Width;
inline constexpr std::uint32_t kTextDrawAddress = exe::Text_Draw;
inline constexpr std::uint32_t kMenuFontAddress = exe::g_MenuFont;
inline constexpr std::uint32_t kPromptDrawAddress = exe::Prompt_Draw;
inline constexpr std::uint32_t kPromptBackAddress = exe::g_PromptBack;
inline constexpr std::uint32_t kPromptAcceptAddress = exe::g_PromptAccept;
inline constexpr std::uint32_t kBackText = 0x15Bu;
inline constexpr std::uint32_t kSelectText = 0x16Au;
inline constexpr std::uint32_t kCardFuncWriteFile = 4u;
inline constexpr std::uint32_t kSaveFileBytes = 0x1980u;
inline constexpr std::uint32_t kSaveHeaderBytes = 0x208u;
inline constexpr std::uint32_t kSaveHeaderSumBytes = 0x204u;         // the header's byte sum is its word at +0x204
inline constexpr std::uint32_t kSaveStateAddress = exe::g_SaveState; // its byte sum after the first word is that word
inline constexpr std::uint32_t kSaveStateBytes = exe::SaveState_size;
// The state's mission word; a save made at a mission's start has its top bit set and restores no position.
inline constexpr std::uint32_t kSaveStateMission = exe::SaveState_mission;
inline constexpr std::uint32_t kSaveStateMissionStart = 0x80000000u;
// A loaded save: the card screen's load (0x8005AAD8) leaves the front end with scene state 7, which restores the state
// (0x800597E8) before Mission_Load, and leave request 6; the front end waits in its LOAD GAME state 5 meanwhile.
inline constexpr std::uint32_t kSceneStateLoadedGame = 7u;
inline constexpr std::uint32_t kLeaveLoadedGame = 6u;
inline constexpr std::uint32_t kFrontEndStateLoadGame = 5u;
inline constexpr std::uint32_t kFrontEndStateTitle = 2u;
inline constexpr std::uint32_t kFrontEndStateMenu = 3u;
// The front end's main menu (module + 0x3104): the cursor, ten items {text, next state, enabled} of 12 bytes from +4,
// the item count at +0x7C. Retail holds LOAD GAME, NEW GAME, OPTIONS with the cursor on NEW GAME. Item text is an
// index into the text table.
inline constexpr std::uint32_t kFrontEndMainMenu = 0x3104u;
inline constexpr std::uint32_t kMenuItems = 0x4u;
inline constexpr std::uint32_t kMenuItemStride = 0xCu;
inline constexpr std::uint32_t kMenuItemNext = 0x4u;
inline constexpr std::uint32_t kMenuItemEnabled = 0x8u;
inline constexpr std::uint32_t kMenuCount = 0x7Cu;
inline constexpr std::uint32_t kMenuItemsMax = 10u;
// The state OPTIONS leads to.
inline constexpr std::uint32_t kFrontEndStateOptions = 6u;
// The pause menu (c12-decomp docs/front-end.md, Pause menu): its page, 1 the menu; a page's list of 12-byte entries
// {type, 4 half words}, a box's {x0, y0, x1, y1} and a text's first its id; and the two views that draw a list, at
// +0xC.
inline constexpr std::uint32_t kPauseCursorAddress = exe::Pause_Cursor;
inline constexpr std::uint32_t kPausePageAddress = exe::g_PausePage;
inline constexpr std::uint32_t kPausePageMenu = 1u;
inline constexpr std::uint32_t kPausePanelAddress = exe::g_PausePanel;
inline constexpr std::uint32_t kPauseRowsAddress = exe::g_PauseRows;
inline constexpr std::uint32_t kPausePanelViewAddress = exe::g_PausePanelView;
inline constexpr std::uint32_t kPauseRowsViewAddress = exe::g_PauseRowsView;
inline constexpr std::uint32_t kPageViewList = 0xCu;
inline constexpr std::uint32_t kPageEntryStride = 0xCu;
inline constexpr std::uint32_t kPageEntryHidden = 0x100u;
inline constexpr std::uint32_t kPageEntryFirst = 0x4u;
inline constexpr std::uint32_t kPageEntryTop = 0x6u;
inline constexpr std::uint32_t kPageEntryBottom = 0xAu;
// The game's own options (c12-decomp docs/front-end.md, Options).
inline constexpr std::uint32_t kOptionFlagsAddress = exe::g_OptionFlags;
inline constexpr std::uint32_t kOptionMono = 0x4u;
inline constexpr std::uint32_t kStreamOutputAddress = exe::g_StreamOutput;
inline constexpr std::uint32_t kStreamStereo = 0x1u;
inline constexpr std::uint32_t kSoundSetMonoAddress = exe::Sound_SetMono;
inline constexpr std::uint32_t kSoundSetStereoAddress = exe::Sound_SetStereo;
inline constexpr std::uint32_t kMusicVolumeAddress = exe::g_MusicVolume;
inline constexpr std::uint32_t kMusicVolumeNowAddress = exe::g_MusicVolumeNow;
inline constexpr std::uint32_t kSpeechVolumeAddress = exe::g_SpeechVolume;
inline constexpr std::uint32_t kStreamVolumeFull = 0x7Fu;
inline constexpr std::uint32_t kEffectsVolumeAddress = exe::g_EffectsVolume;
inline constexpr std::uint32_t kEffectsVolumeNowAddress = exe::g_EffectsVolumeNow;
inline constexpr std::uint32_t kEffectsVolumeFull = 0x3FFFu;
inline constexpr std::uint32_t kStreamFlagsAddress = exe::g_StreamFlags;
inline constexpr std::uint32_t kStreamPlaying = 0x40u;
inline constexpr std::uint32_t kStreamSpeech = 0x20u;
inline constexpr std::uint32_t kStreamTrackLevelAddress = exe::g_StreamTrackLevel;
inline constexpr std::uint32_t kStreamSetVolumeAddress = exe::Stream_SetVolume;
inline constexpr std::uint32_t kFogBuildTableAddress = exe::Fog_BuildTable;
// Sound_Play(sound, 0, 0, 0, 0), the fifth argument on the stack.
inline constexpr std::uint32_t kSoundPlayAddress = exe::Sound_Play;
inline constexpr std::uint32_t kMenuMoveSoundAddress = exe::g_MenuMoveSound;
inline constexpr std::uint32_t kMenuAcceptSoundAddress = exe::g_MenuAcceptSound;
inline constexpr std::uint32_t kRetailMainMenuCount = 3u;
inline constexpr std::uint32_t kLoadGameText = 0x157u;
inline constexpr std::uint32_t kTextTableAddress = exe::g_TextTable;

// VisorAim_Update, once a tick from the player's own update while the visor (mode 1, held on kControlVisorAction) or a
// mounted view (mode 2) is up: turns the view by half the crosshair's angle off the centre. Its state: mode, pitch and
// yaw (u16 each, 4096 a turn), the player object, the hum's sound handle, the crosshair's column and row, its unit
// vector (4.12), the pitch and yaw rates (words) and the crosshair's d-pad speeds. The angles come from the crosshair
// scaled to the camera's depth range, read as a signed half word. The pitch is held to kVisorPitchLimit either way.
inline constexpr std::uint32_t kVisorAimUpdateAddress = exe::VisorAim_Update;
inline constexpr std::uint32_t kVisorModeAddress = exe::g_VisorMode;
inline constexpr std::uint16_t kVisorModeWorn = 1u;
inline constexpr std::uint32_t kVisorPitchAddress = exe::g_VisorPitch;
inline constexpr std::uint32_t kVisorYawAddress = exe::g_VisorYaw;
inline constexpr std::uint32_t kVisorPlayerAddress = exe::g_VisorPlayer;
inline constexpr std::uint32_t kVisorSoundAddress = exe::g_VisorHum;
inline constexpr std::uint32_t kNoSound = 0xFFFFFFFFu;
inline constexpr std::uint32_t kVisorCrosshairAddress = exe::g_VisorCrosshair;
inline constexpr std::int32_t kVisorCentreX = 0x100;
inline constexpr std::int32_t kVisorCentreY = 0x78;
inline constexpr std::uint32_t kVisorDirectionAddress = exe::g_VisorDirection;
inline constexpr std::uint32_t kVisorPitchRateAddress = exe::g_VisorPitchRate;
inline constexpr std::uint32_t kVisorYawRateAddress = exe::g_VisorYawRate;
inline constexpr std::uint32_t kVisorCrosshairSpeedAddress = exe::g_VisorCrosshairSpeed;
inline constexpr double kVisorPitchLimit = 0x31C;
inline constexpr std::uint32_t kVisorSoundUpdateAddress = exe::Sound_SetParameter; // (handle, 0, 1)
inline constexpr std::uint32_t kVisorTickEndAddress = exe::Player_UpdateHeldObject;
inline constexpr std::uint32_t kControlVisorAction = exe::ControlTable_visor;
inline constexpr std::uint32_t kButtonTakenByVisor = 4u;
// The active pad's port (u16), its mode (u16, bit 6 while its sticks report) and each port's stick bytes (left x, y,
// right x, y).
inline constexpr std::uint32_t kPadPortAddress = exe::g_PadPort;
inline constexpr std::uint32_t kPadModeAddress = exe::g_PadMode;
inline constexpr std::uint16_t kPadModeAnalog = 0x40u;
inline constexpr std::uint32_t kPadSticksAddress = exe::g_PadSticks;
inline constexpr std::uint32_t kPadStateStride = 0x30u;
// The four direction actions, each with the kButtonFlags and kButtonTaken words of the control table's records.
inline constexpr std::uint32_t kAimUpActionAddress = exe::g_ButtonRecords;
inline constexpr std::uint32_t kAimDownActionAddress = exe::g_ActionDown;
inline constexpr std::uint32_t kAimLeftActionAddress = exe::g_ActionLeft;
inline constexpr std::uint32_t kAimRightActionAddress = exe::g_ActionRight;
// The player object's body record, its yaw and the flag that it was turned; its actor's flags; its class's eye height.
inline constexpr std::uint32_t kObjectBody = exe::Object_body;
inline constexpr std::uint32_t kBodyYaw = exe::Body_yaw;
inline constexpr std::uint32_t kBodyTurned = exe::Body_turned;
inline constexpr std::uint32_t kObjectActor = exe::Object_actor;
inline constexpr std::uint32_t kActorFlags = exe::Actor_flags;
inline constexpr std::uint32_t kActorCrouched = 0x40000000u;
inline constexpr std::uint32_t kClassEyeHeight = exe::ObjectClass_eyeHeight;
// A MATRIX's translation words.
inline constexpr std::uint32_t kMatrixTranslation = exe::Matrix_translation;

// The weapon in hand and those carried (WeaponChoice).
inline constexpr std::uint32_t kWeaponNextAddress = exe::Weapon_Next;
inline constexpr std::uint32_t kWeaponSelectAddress = exe::Weapon_Select;
inline constexpr std::uint32_t kWeaponGiveAddress = exe::Weapon_Give;
inline constexpr std::uint32_t kWeaponRecordsAddress = exe::g_WeaponRecords;
inline constexpr std::uint32_t kWeaponRecordBytes = 0x34u;
inline constexpr std::uint32_t kWeaponRecordItem = exe::WeaponRecord_item;
inline constexpr std::uint32_t kInventoryItemsAddress = exe::g_InventoryItems;
inline constexpr std::uint32_t kInventoryItemBytes = 4u;
inline constexpr std::uint32_t kInventoryItemCharge = exe::InventoryItem_charge;
inline constexpr std::uint16_t kSecondAttackCharged = 0x1000u;
inline constexpr std::uint32_t kPlayerDieAddress = exe::Player_Die;
inline constexpr std::uint32_t kCurrentWeaponAddress = exe::g_CurrentWeapon;
inline constexpr std::uint32_t kWeaponsHeldAddress = exe::g_WeaponsHeld;
inline constexpr std::uint32_t kWeapons = 6u; // the ids above are a fixed gun's

// For the debug menu: a load page waits for a press while its flags (u16) have the bit, once its text is written out; a
// cinema can be skipped from its 30th tick unless its flags have the bit, and ends by itself once they have the skipped
// ones; and Vaughan's body keeps his place in 4096ths and in s16 beside the object's.
inline constexpr std::uint32_t kLoadPageShownAddress = exe::g_LoadPageShown;
inline constexpr std::uint32_t kLoadPageFlagsAddress = exe::g_LoadPageFlags;
inline constexpr std::uint32_t kLoadPageTextAddress = exe::g_LoadPageText;
inline constexpr std::uint16_t kLoadPageWaits = 0x4u;
inline constexpr std::uint32_t kCinemaFlags = exe::Cinema_flags;
inline constexpr std::uint32_t kCinemaTicks = exe::Cinema_ticks;
inline constexpr std::uint32_t kCinemaKeepsStream = exe::Cinema_keepsStream;
inline constexpr std::uint32_t kCinemaSkipFrom = 30u;
inline constexpr std::uint32_t kCinemaNoSkip = 0x400000u;
inline constexpr std::uint32_t kCinemaSkipped = 0x880000u;
inline constexpr std::uint32_t kStreamSpeaks = 0x20u;
inline constexpr std::uint32_t kStreamEndAddress = exe::Stream_End;
inline constexpr std::uint32_t kRecordKind = exe::ObjectRecord_kind;
inline constexpr std::uint16_t kKindGunSeat = 0x14u;
inline constexpr std::uint32_t kGunSeatFlags = exe::GunSeatState_flags;
inline constexpr std::uint32_t kGunSeatHis = 0x8u;
inline constexpr std::uint32_t kGunSeatTakenAt = exe::GunSeatState_takenAt;
inline constexpr std::uint16_t kKindMountedGun = 0x11u;
inline constexpr std::uint32_t kVisorSetModeAddress = exe::Visor_SetMode; // (mode, object)
inline constexpr std::uint32_t kVisorModeGun = 2u;
// A mounted gun's limits (s16 angles), its zoom (u16, kGunNoZoom down to a third) and its motor, which speeds up while
// the gun turns (words).
inline constexpr std::uint32_t kGunYawLeast = exe::MountedGunState_yawLeast;
inline constexpr std::uint32_t kGunYawMost = exe::MountedGunState_yawMost;
inline constexpr std::uint32_t kGunPitchLeast = exe::MountedGunState_pitchLeast;
inline constexpr std::uint32_t kGunPitchMost = exe::MountedGunState_pitchMost;
inline constexpr std::uint32_t kGunZoom = exe::MountedGunState_zoom;
inline constexpr double kGunNoZoom = 4096.0;
inline constexpr std::uint32_t kGunMotor = exe::MountedGunState_motor;
inline constexpr std::uint32_t kGunMotorMost = 0x1D00u;
inline constexpr std::uint32_t kGunMotorStep = exe::MountedGunState_motorStep;
inline constexpr std::uint32_t kGunMotorStepTurning = 8u;
inline constexpr std::uint32_t kBodyExact = exe::Body_exact;
inline constexpr std::uint32_t kBodyPosition = exe::Body_position;

// The third-person shooter mode (game/shooter); evidence in c12-decomp docs/player-and-weapons.md.
// The look at the end of a tick's updates, and the shake added to the camera's source before them.
inline constexpr std::uint32_t kViewCollectCellsAddress = exe::View_CollectCells; // (camera)
inline constexpr std::uint32_t kCameraShakeAddress = exe::Camera_Shake;
inline constexpr std::uint32_t kCameraControllerPosition = exe::CameraController_position;
inline constexpr std::uint32_t kRigYaw = exe::CameraRig_yaw;
inline constexpr std::uint32_t kCameraRigAddress = exe::g_CameraRig;
inline constexpr std::uint32_t kCameraFollows = exe::CameraController_follows; // the MATRIX it follows
inline constexpr std::uint32_t kCameraAttributes = exe::CameraController_attributes;
inline constexpr std::uint32_t kCameraActive = 0x1u;
inline constexpr std::uint32_t kCameraLeaveLockOnAddress = exe::Camera_LeaveLockOn;
// The yaw the left stick is relative to (a word), the body yaw a tick starts from, and the tick's movement bits.
inline constexpr std::uint32_t kMoveYawAddress = exe::g_MoveYaw;
inline constexpr std::uint32_t kPlayerYawAddress = exe::g_PlayerYaw;
inline constexpr std::uint32_t kPlayerMoveBitsAddress = exe::g_PlayerMoveBits;
inline constexpr std::uint32_t kMoveByStick = 0x1u;
// Player_Move(player, strafe); the actor's speed 0..0x7F and yaw, its actions of the tick, and the body's.
inline constexpr std::uint32_t kPlayerMoveAddress = exe::Player_Move;
inline constexpr std::uint32_t kActorMoveSpeed = exe::Actor_moveSpeed;
inline constexpr std::uint32_t kActorMoveYaw = exe::Actor_moveYaw;
inline constexpr std::uint32_t kStickRuns = 0x7Du; // from here the guest runs, and running never strafes
inline constexpr std::uint32_t kActorActions = exe::Actor_actions;
inline constexpr std::uint32_t kActorAimTicks = exe::Actor_aimTicks; // u16, counting down from a shot
inline constexpr std::uint32_t kControlFireAction = exe::ControlTable_fire;
inline constexpr std::uint32_t kWeaponBlade = 0u;
inline constexpr std::uint32_t kWeaponMuzzle = exe::WeaponState_muzzle; // s16, in the weapon's axes
inline constexpr std::uint32_t kActionRun = 0x10u;
inline constexpr std::uint32_t kActionWalk = 0x20u;
inline constexpr std::uint32_t kActorRunning = 0x10u;
inline constexpr std::uint32_t kActorWalking = 0x20u;
inline constexpr std::uint32_t kActorClimbing = 0x4000000u;
inline constexpr std::uint32_t kActorInVisor = 0x8000000u; // or in a mounted view
inline constexpr std::uint32_t kActorPushing = 0x10000000u;
inline constexpr std::uint32_t kBodySpeed = exe::Body_speed;
inline constexpr std::uint32_t kBodyMovesForward = 0x8u;
inline constexpr std::uint32_t kBodyMovesBack = 0x10u;
inline constexpr std::uint32_t kBodyRuns = 0x80u;
// An object as a target, and its model's flags.
inline constexpr std::uint32_t kObjectTargetKind = exe::Object_targetKind;
inline constexpr std::uint8_t kTargetable = 0x2u;
inline constexpr std::uint32_t kObjectTargetSide = exe::Object_targetSide; // negative: dying, or no target
inline constexpr std::uint32_t kObjectCentre = exe::Object_centre;
inline constexpr std::uint32_t kObjectHealth = exe::Object_health;
inline constexpr std::uint32_t kObjectHeld = exe::Object_held;
inline constexpr std::uint32_t kObjectBlendAnimation = exe::Object_blendAnimation;
inline constexpr std::uint8_t kBlendWholeBody = 3u;
inline constexpr std::uint32_t kSkeletonFlags = exe::Skeleton_flags;
inline constexpr std::uint32_t kSkeletonHidden = 0x1u;
inline constexpr std::uint32_t kJointMatrix = 0x30u;
// The player's Targeting record.
inline constexpr std::uint32_t kPlayerTargeting = exe::PlayerState_targeting;
inline constexpr std::uint32_t kTargetingUpdateAddress = exe::Targeting_Update; // (targeting)
inline constexpr std::uint32_t kTargetingTargetAddress = exe::Targeting_Target;
inline constexpr std::uint32_t kTargetingFlags = exe::Targeting_flags;
inline constexpr std::uint16_t kTargetingHasPoint = 0x1u;
inline constexpr std::uint16_t kTargetingInFront = 0x4u;
inline constexpr std::uint16_t kTargetingKept = 0x40u;
inline constexpr std::uint32_t kTargetingMarker = exe::Targeting_marker;
inline constexpr std::uint32_t kTargetingFound = exe::Targeting_target;
inline constexpr std::uint32_t kTargetingLocked = exe::Targeting_locked;
inline constexpr std::uint32_t kTargetingInViewCount = exe::Targeting_inViewCount;
inline constexpr std::uint32_t kTargetingActive = exe::Targeting_active;
inline constexpr std::uint32_t kTargetingHasTarget = exe::Targeting_hasTarget;
inline constexpr std::uint32_t kTargetingMarkerTicks = exe::Targeting_markerTicks;
inline constexpr std::uint16_t kMarkerTicks = 0xFu;
inline constexpr std::uint32_t kTargetingHealthTicks = exe::Targeting_healthTicks;
inline constexpr std::uint32_t kTargetingAimPoint = exe::Targeting_aimPoint;
inline constexpr std::uint32_t kTargetingShownHealth = exe::Targeting_shownHealth;
// Shots: the weapon's matrix, the beam's and the rocket's own start, and the traces.
inline constexpr std::uint32_t kWeaponPlaceAddress = exe::Weapon_Place;
inline constexpr std::uint32_t kWeaponFireBeamAddress = exe::Weapon_FireBeam;
inline constexpr std::uint32_t kWeaponFireSalvoAddress = exe::Weapon_FireSalvo;
inline constexpr std::uint32_t kRocketTargetReturn = exe::Weapon_FireRocketTargetReturn;
inline constexpr std::uint32_t kMatrixLookAtAddress = exe::Matrix_LookAt; // (matrix, s32 target, s32 up)
inline constexpr std::uint32_t kWorldTraceAddress =
    exe::World_Trace; // (from, to, reject, require, objects, ignore, hit)
inline constexpr std::uint32_t kObjectTraceAddress =
    exe::Object_Trace; // (from, to, flags, reject, require, ignore, hit)
inline constexpr std::uint32_t kTraceHitObject = exe::TraceHit_object;
inline constexpr std::uint32_t kTraceHitBytes = exe::TraceHit_size;
inline constexpr std::uint32_t kShotRequires = 0x4000400u;
inline constexpr std::uint32_t kShotObjectFlags = 0x548u;
inline constexpr std::uint32_t kCameraRejects = 0x40000020u;
inline constexpr std::uint32_t kHudDrawAddress = exe::Hud_Draw;
// The marks at a target of the guest's lock-on.
inline constexpr std::uint32_t kTargetingDrawAddress = exe::Targeting_Draw;
inline constexpr std::uint32_t kFindPushAddress = exe::Player_FindPush;
inline constexpr std::uint32_t kFindClimbAddress = exe::Player_FindClimb;
inline constexpr std::uint32_t kUpdateSightAddress = exe::Player_UpdateSight;
inline constexpr std::uint32_t kPlayerSightSpot = exe::PlayerState_sightSpot; // Effect pointer
// Player_SelectAnimation(player, entries): the count, each entry led by its id (u16) and with its speed at +4. What the
// arms do with a gun while he runs, and the same standing.
inline constexpr std::uint32_t kSelectAnimationAddress = exe::Player_SelectAnimation;
inline constexpr std::uint32_t kAnimationEntryBytes = 0x10u;
inline constexpr std::uint32_t kAnimationSpeed = 0x4u;
inline constexpr std::uint16_t kGunLowTargeting = 0x37u;
inline constexpr std::uint16_t kGunRaisedTargeting = 0x38u;
inline constexpr std::uint16_t kGunLow = 0x3Cu;
inline constexpr std::uint16_t kGunRaised = 0x3Du;
inline constexpr std::uint16_t kGunFiresLow = 0x45u;
inline constexpr std::uint16_t kGunFires = 0x46u;
inline constexpr std::uint16_t kGunFiresSecondLow = 0x4Du;
inline constexpr std::uint16_t kGunFiresSecond = 0x4Eu;

} // namespace c12
