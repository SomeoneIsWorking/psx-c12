// title_facts.h — measured guest addresses C-12's own code reads; evidence in docs/re-frontier.md.

#pragma once

#include "guest_address_range.h"
#include "guest_packet_pool_windows.h"

#include <cstdint>

namespace c12 {

// libetc VSync entry and vs-count, libcd CD command entry, title's CdReadySync wrapper.
inline constexpr std::uint32_t kVSyncAddress = 0x800A1758u;
inline constexpr std::uint32_t kVSyncQueryCounterAddress = 0x800EEB98u;
inline constexpr std::uint32_t kCdCommandAddress = 0x800B4CA8u;
inline constexpr std::uint32_t kCdReadySyncAddress = 0x800ABD98u;

// libcd CdRead(sectors, buf, mode) and CdReadSync(mode, result); the loader FUN_800abce4 blocks on both.
inline constexpr std::uint32_t kCdReadAddress = 0x800AF9D4u;
inline constexpr std::uint32_t kCdReadSyncAddress = 0x800AFB70u;

// libcd work area written by CdLastPos: position, then mode.
inline constexpr std::uint32_t kCdLastPositionAddress = 0x800EEED0u;
inline constexpr std::uint32_t kCdLastModeAddress = 0x800EEED4u;

// libcd CdReadyCallback slot and data-ready status.
inline constexpr std::uint32_t kCdReadyCallbackSlotAddress = 0x800EEEBCu;
// DMACallback's table, a word a channel. The speech stream's end marks are handled in channel 3's (0x80057EC0), the
// sound uploads' ends in channel 4's.
inline constexpr std::uint32_t kDmaCallbackTableAddress = 0x800EEE74u;
inline constexpr std::uint8_t kCdReadyStatus = 1u;

// Command-status callback slot; the guest installs FUN_80057f7c, which sets 0x800F0778 and decrements 0x800F0758.
inline constexpr std::uint32_t kCdCommandStatusCallbackSlotAddress = 0x800EEEB8u;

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
inline constexpr std::uint32_t kSceneStateAddress = 0x800F1B40u;
inline constexpr std::uint32_t kSceneStateRunning = 3u;
inline constexpr std::uint32_t kLeaveRequestAddress = 0x800F1B44u;
inline constexpr std::uint32_t kLeaveNextMission = 5u;
inline constexpr std::uint32_t kMissionIndexAddress = 0x800F1520u;
inline constexpr std::uint32_t kMissionSectionAddress = 0x800F1528u;
inline constexpr std::uint32_t kFrameLoopVSyncReturn = 0x80038104u;
// The front end (scene state 6) runs the module whose buffer the slot gp+0x29C holds (RELOCS/GT.LVB); offsets are
// from that buffer: its frame's VSync(2) return, its state word (1 the publisher card) and the card's frame count,
// which lets buttons end the card only below kFrontEndCardButtonsFrom.
inline constexpr std::uint32_t kSceneStateFrontEnd = 6u;
inline constexpr std::uint32_t kModuleSlotAddress = 0x800EFEACu;
// A module buffer starts with its section count and one {offset, code bytes, relocations} per section.
inline constexpr std::uint32_t kModuleCodeBytes = 0x8u;
inline constexpr std::uint32_t kModuleHeaderBytes = 0x20u;
inline constexpr std::uint32_t kFrontEndFrameVSyncReturn = 0x1848u;
inline constexpr std::uint32_t kFrontEndState = 0x35E4u;
inline constexpr std::uint32_t kFrontEndStateCard = 1u;
inline constexpr std::uint32_t kFrontEndCardHold = 0x3628u;
inline constexpr std::uint32_t kFrontEndCardButtonsFrom = 0x96u;
// The buttons pressed this frame (gp+0xA54, the pad scan's edges) and Start/Cross, the title's confirm.
inline constexpr std::uint32_t kPressedButtonsAddress = 0x800F0664u;
inline constexpr std::uint32_t kHeldButtonsAddress = 0x800F0660u; // gp+0xA50
inline constexpr std::uint32_t kPressedUp = 0x4u;
inline constexpr std::uint32_t kPressedDown = 0x8u;
inline constexpr std::uint32_t kPressedBack = 0x10u;
inline constexpr std::uint32_t kPressedAccept = 0x20u;
inline constexpr std::uint32_t kPressedLeft = 0x1u;
inline constexpr std::uint32_t kPressedRight = 0x2u;
inline constexpr std::uint32_t kConfirmButtons = 0x1020u;

// Pad_Scan, the active cinema (gp+0xA70, 0 when none) and the control table (gp+0x154): a pointer per action to its
// button record, Pause at +0x20 and the cinema skip at +0x28. A record's flags (u16) have bit 1 while the button is
// down.
inline constexpr std::uint32_t kPadScanAddress = 0x80043DECu;
inline constexpr std::uint32_t kActiveCinemaAddress = 0x800F0680u;
inline constexpr std::uint32_t kControlTableAddress = 0x800EFD64u;
inline constexpr std::uint32_t kControlPauseAction = 0x20u;
inline constexpr std::uint32_t kControlSkipAction = 0x28u;
inline constexpr std::uint32_t kButtonFlags = 0x6u;
// Its owner (u32) is the reader that took the press, 0 when none has.
inline constexpr std::uint32_t kButtonTaken = 0x8u;
inline constexpr std::uint16_t kButtonDown = 0x2u;

// Camera_ManualInput (once a tick from Camera_Update, with the camera controller in a0) reads g_PadRightStick's y
// (0x800F1B78 + 0xA, -128..127, +y down), which Pad_Scan fills while the pad is analog. The controller's one-shot mode
// request (+0x3A, u16) runs mode 1 of Camera_Mode's table (0x800C80BC) the next tick its manual targets are unset: the
// manual yaw target from its target's yaw (*(+0x48) + 2). R3's bit in the scan's pressed word, which no action reads.
// Evidence in c12-decomp docs/re-frontier.md (camera.manual-input).
inline constexpr std::uint32_t kCameraManualInputAddress = 0x80015BB0u;
inline constexpr std::uint32_t kPadRightStickY = 0x800F1B82u;
inline constexpr std::uint32_t kCameraModeRequest = 0x3Au;
inline constexpr std::uint16_t kCameraModeBehindTarget = 1u;
inline constexpr std::uint16_t kRecentreButton = 0x8000u;
// The controller's orbit angles, 4096 a turn, and the manual targets Camera_FollowAngles puts them at the same tick, -1
// for none. The pitch stays within the limits, counted from straight down (-0x400); a larger one lowers the camera. The
// flags (+0x18) mark which target is the player's; bit 2 is cleared with either.
inline constexpr std::uint32_t kCameraOrbitPitch = 0x20u;
inline constexpr std::uint32_t kCameraOrbitYaw = 0x22u;
inline constexpr std::uint32_t kCameraManualPitch = 0x2Cu;
inline constexpr std::uint32_t kCameraManualYaw = 0x2Eu;
inline constexpr std::uint16_t kCameraNoTarget = 0xFFFFu;
inline constexpr std::uint32_t kCameraControllerFlags = 0x18u;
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
inline constexpr std::uint32_t kLevelTableAddress = 0x800D1F78u;
inline constexpr std::uint32_t kLevelRecordStride = 0x5Cu;
inline constexpr std::uint32_t kLevelModuleName = 0x0u;
inline constexpr std::uint32_t kLevelNextMission = 0x36u;
inline constexpr std::uint32_t kFirstMission = 2u;
inline constexpr std::uint32_t kLevelModuleNameMax = 32u;
inline constexpr std::uint32_t kLastMission = 0x17u;

// The gameplay loop's draw section Game_Draw(mode) and its mode word (0 in play, 1 in the pause view).
inline constexpr std::uint32_t kDrawSectionAddress = 0x80038440u;
inline constexpr std::uint32_t kGameModeAddress = 0x800F1B4Cu;
// A camera record (the list at gp+0xC90; the main one at gp+0x9E4): its ordering table length (u16), its two tables
// by buffer parity and the one being built, which Gfx_SwapAndSubmit sets after the VSync.
inline constexpr std::uint32_t kCameraTableLength = 0x6Cu;
inline constexpr std::uint32_t kCameraBuildTable = 0x7Cu;
// Its table length's log2 and its table shift (u16s), its two tables (+0x74, +0x78 by buffer parity) and the record's
// size before them: the camera allocator lays the two tables inline after the record.
inline constexpr std::uint32_t kCameraTableLog2 = 0x6Eu;
inline constexpr std::uint32_t kCameraTableShift = 0x70u;
inline constexpr std::uint32_t kCameraTables = 0x74u;
inline constexpr std::uint32_t kCameraRecordBytes = 0x1BCu;
// Its depth range (u16): Camera_SetDepthRange(camera, n) makes it 1 << (15 - n) and the table shift (+0x70) the one
// that spans it with the table, so the range is the length << shift; models cull past the table, effects past the
// range. Its projection distance H (u16) and fog near and far (words) are what the binders pass SetFogNearFar(near,
// far, H), which loads the GTE depth cue unless far - near < 100. Camera_DrawLists and Camera_Apply bind a camera: GTE
// view, depth cue, and the scratchpad drawing camera, shift, length and table that every later draw reads.
inline constexpr std::uint32_t kCameraDepthRange = 0x72u;
inline constexpr std::uint32_t kCameraProjection = 0xC4u;
inline constexpr std::uint32_t kCameraFogNear = 0xD0u;
inline constexpr std::uint32_t kCameraFogFar = 0xD4u;
inline constexpr std::uint32_t kCameraDrawListsAddress = 0x8009C830u;
inline constexpr std::uint32_t kCameraApplyAddress = 0x8009CA4Cu;
inline constexpr std::uint32_t kSetFogNearFarAddress = 0x800AF364u;
// Gfx_SwapAndSubmit links each camera's two DR_ENV packets (+0x30 and +0x3C, 0x1C apart by buffer parity) into the
// last slot of its build table before DrawOTag, unless flag bit 0 at +8 is set; the parity word is gp+0xCB8.
inline constexpr std::uint32_t kCameraFlags = 0x8u;
inline constexpr std::uint32_t kCameraDrawEnvironment = 0x30u;
inline constexpr std::uint32_t kCameraDrawEnvironmentPair = 0xCu;
inline constexpr std::uint32_t kCameraDrawEnvironmentStride = 0x1Cu;
inline constexpr std::uint32_t kBufferParityAddress = 0x800F08C8u;
inline constexpr std::uint32_t kGfxSwapAndSubmitAddress = 0x800A0B80u;
// Camera_ClearTables(camera) clears both of a camera's tables to its length (+0x6C), for every camera when the screen
// is reset around a load.
inline constexpr std::uint32_t kCameraClearTablesAddress = 0x8009C7E8u;
// The live camera records (gp+0xC90): a ring from this sentinel through each record's first word, which
// Gfx_SwapAndSubmit walks; the main camera pointer (gp+0x9E4) keeps a freed record until the next mission sets it.
inline constexpr std::uint32_t kCameraListAddress = 0x800F08A0u;
// Effect_Draw(effect, camera) culls past the camera's range (+0x72) and links into its build table; with
// kEffectRangeSized in the effect's flags (+0xC) it also scales the effect by that range over its depth, read through
// the drawing camera (kDrawCameraAddress).
inline constexpr std::uint32_t kEffectDrawAddress = 0x80086EECu;
inline constexpr std::uint32_t kEffectFlags = 0xCu;
inline constexpr std::uint32_t kEffectRangeSized = 0x20u;
// Its source transform: a MATRIX of the camera's world rotation and position, which Camera_BuildMatrices makes the
// view.
inline constexpr std::uint32_t kCameraSourceTransform = 0x80u;
// The camera cuts the game declares (c12-decomp docs/frame-loop.md, Camera cuts). Camera_Snap(controller, look-at,
// position, ...) writes a controller's view straight into its rig (controller + 0x40), whose MATRIX at +0xC is the main
// camera's source with the position at +0x20; Camera_SetAttributes snaps on a zone change it does not ease, and
// Camera_PlaceAround (Camera_Update's placement request, a level start) re-places the camera around its target.
// The cinema driver Cinema_ApplyCamera snaps every tick a script keys the camera, so its snap is a shot change only
// when it moves the camera farther than its keyed motion does.
inline constexpr std::uint32_t kCameraSnapAddress = 0x80016BB4u;
inline constexpr std::uint32_t kCameraPlaceAroundAddress = 0x8001A87Cu;
inline constexpr std::uint32_t kCinemaCameraSnapReturn = 0x80047400u;
inline constexpr std::uint32_t kCameraControllerRig = 0x40u;
inline constexpr std::uint32_t kCameraControllerLookAt = 0xB4u;
inline constexpr std::uint32_t kRigSourceTransform = 0xCu;
inline constexpr std::uint32_t kRigPosition = 0x20u;
// Camera_DrawLists' scratchpad draw state: the table being linked into (its length a u16), and the packet pool's cursor
// and end.
inline constexpr std::uint32_t kDrawTableLengthAddress = 0x1F800066u;
inline constexpr std::uint32_t kDrawTableAddress = 0x1F800068u;
inline constexpr std::uint32_t kPacketCursorAddress = 0x1F80006Cu;
inline constexpr std::uint32_t kFrameCountAddress = 0x800F08C4u; // gp+0xCB4, one a frame of the scene loop
inline constexpr std::uint32_t kPacketEndAddress = 0x1F800070u;
// ScreenEffect_Draw runs the active screen effect once a gameplay frame, before Game_Draw. Visor_Draw (effect 2) builds
// the visor's rounded frame first when it fits: a LINE_G2 from x 0 and one from x 512 on each of 176 rows, end to end
// from the cursor.
inline constexpr std::uint32_t kScreenEffectDrawAddress = 0x8008F940u;
inline constexpr std::uint32_t kVisorDrawAddress = 0x80090214u;
inline constexpr std::uint32_t kVisorFrameRows = 0xB0u;
inline constexpr std::uint32_t kVisorFrameLineBytes = 0x14u;
// The object list: a head word, records linked by +4 up to the sentinel, each with its class (draw method at
// class + 0x84) and its world MATRIX.
inline constexpr std::uint32_t kObjectListHead = 0x800F1100u;
inline constexpr std::uint32_t kObjectListSentinel = 0x800F10FCu;
inline constexpr std::uint32_t kObjectNext = 0x4u;
inline constexpr std::uint32_t kObjectClass = 0xCu;
inline constexpr std::uint32_t kObjectTransform = 0x14u;
// A skinned object's skeleton slot (the skeleton's address), its joint count (u16) and its joints, kJointStride
// bytes apart (Skeleton_Translate); each joint's animation clock (a pointer to its time word) and track (Anim_Sample).
inline constexpr std::uint32_t kObjectSkeleton = 0x88u;
inline constexpr std::uint32_t kSkeletonJointCount = 0x1Eu;
inline constexpr std::uint32_t kSkeletonJoints = 0x24u;
inline constexpr std::uint32_t kJointStride = 0x70u;
inline constexpr std::uint32_t kJointClock = 0x4u;
inline constexpr std::uint32_t kJointTrack = 0x8u;

// Bounds screen tests, one per bounding type (the vtables at g_BoundsTypes 0x801030F0, slot +4): the box projects its
// eight corners, the sphere its centre and radius, against the drawing camera's screen size (camera + 0x14 width,
// + 0x16 height) at the GTE's OFX/OFY; 0 culls, 1 straddles an edge, 2 is wholly inside.
inline constexpr std::uint32_t kBoundsBoxScreenTestAddress = 0x800A9E78u;
inline constexpr std::uint32_t kBoundsSphereScreenTestAddress = 0x800AA130u;
// Square root by table (0x800EEB38); the sphere test passes its radius word through it.
inline constexpr std::uint32_t kBoundsRadiusAddress = 0x800A1E8Cu;
inline constexpr std::uint32_t kDrawCameraAddress = 0x1F800060u;
inline constexpr std::uint32_t kCameraScreenWidth = 0x14u;

// World view frustum corner builder, its table (four 8-byte s16 x, y, z entries) and the zone words it reads.
inline constexpr std::uint32_t kViewFrustumBuilderAddress = 0x800660D8u;
inline constexpr std::uint32_t kViewFrustumCornerTableAddress = 0x800F9378u;
inline constexpr std::uint32_t kFrustumCornerCount = 4u;
inline constexpr std::uint32_t kFrustumCornerStride = 8u;
// 16.16 words: projection distance H in the high half, frustum reach in the full word.
inline constexpr std::uint32_t kZoneProjectionDistanceAddress = 0x800F921Cu;
inline constexpr std::uint32_t kZoneFrustumReachAddress = 0x800F9220u;
// Normalizes the (x, y, z) word triple at a0, writing the result to a1.
inline constexpr std::uint32_t kVectorNormalizeAddress = 0x800A1F10u;

// Model_Draw(instance, camera) and the face loop under it, which projects and stores every model face.
inline constexpr std::uint32_t kModelDrawAddress = 0x800A39C8u;
inline constexpr std::uint32_t kModelFacesAddress = 0x800B9AD4u;

// Static_Draw: the GAME OVER static, in the main camera's nearest slot. Its last packet is the subtractive TILE over
// the buffer; below it lie the noise sprites, each 0x18 bytes with a shuffled palette's upload (A0 at +0x1C) behind it.
inline constexpr std::uint32_t kStaticDrawAddress = 0x8008186Cu;
inline constexpr std::uint32_t kStaticTileBytes = 0x14u;
inline constexpr std::uint32_t kStaticSpriteBytes = 0x5Cu;
inline constexpr std::uint32_t kStaticUploadCommand = 0x1Cu;
inline constexpr std::uint32_t kUploadCommand = 0xA0000000u;

// World terrain polygon pass and the guest words it reads; the header is the zone/visibility state block.
inline constexpr std::uint32_t kWorldMeshPassAddress = 0x8006769Cu;
inline constexpr std::uint32_t kWorldHeaderAddress = 0x800F91E4u;
inline constexpr std::uint32_t kWorldAttributeTableAddress = 0x800F08E0u;
inline constexpr std::uint32_t kWorldShadeTablesAddress = 0x800F9E00u;
inline constexpr std::uint32_t kWorldPassSaveAreaAddress = 0x800F9E10u;
// Subdivision tables in the executable's data: midpoint index pairs per shape, packet slot tables per shape and level.
inline constexpr std::uint32_t kQuadMidpointPairsAddress = 0x800D8728u;
inline constexpr std::uint32_t kTriMidpointPairsAddress = 0x800D875Au;
inline constexpr std::uint32_t kQuadCoarseSlotsAddress = 0x800D8774u;
inline constexpr std::uint32_t kQuadFineSlotsAddress = 0x800D87E0u;
inline constexpr std::uint32_t kTriCoarseSlotsAddress = 0x800D890Cu;
inline constexpr std::uint32_t kTriFineSlotsAddress = 0x800D8954u;

// Visible-cell collector (FUN_800684C0) and the guest words and helpers it reads; evidence in docs/re-frontier.md.
inline constexpr std::uint32_t kCellCollectorAddress = 0x800684C0u;
// The game's gp is 0x800EFC10; these are its gp-relative words.
inline constexpr std::uint32_t kWorldLevelPointerAddress = 0x800F06B8u;   // gp+0xAA8
inline constexpr std::uint32_t kCameraPointerAddress = 0x800F05F4u;       // gp+0x9E4
inline constexpr std::uint32_t kGroundBandAddress = 0x800F0828u;          // gp+0xC18, s16
inline constexpr std::uint32_t kGroundPlaneLowAddress = 0x800F0830u;      // gp+0xC20
inline constexpr std::uint32_t kGroundPlaneHighAddress = 0x800F0834u;     // gp+0xC24
inline constexpr std::uint32_t kGroundDistanceLimitAddress = 0x800F0838u; // gp+0xC28
// Zone flag word at header+4 (1 paged, 2 trim leading polygons, 4 trim trailing) and the projection distance H.
inline constexpr std::uint32_t kWorldHeaderFlagsAddress = kWorldHeaderAddress + 4u;
inline constexpr std::uint32_t kZoneProjectionPlaneAddress = 0x800F921Eu;
// Zero-terminated list of the cell records the collector flagged; 150 entries plus the terminator fill it.
inline constexpr std::uint32_t kVisibleCellListAddress = 0x800F9AA4u;
inline constexpr std::uint32_t kRetailCellCapacity = 0x96u;
inline constexpr std::uint32_t kCellGroupStride = 12u;
// Footprint row tables, 64 s16 rows each: first column then last column.
inline constexpr std::uint32_t kFootprintFirstColumnAddress = 0x800F9E34u;
inline constexpr std::uint32_t kFootprintLastColumnAddress = 0x800F9EB4u;
inline constexpr std::uint32_t kGridDimension = 64u;
// Scaled-identity matrix constant the collector's cell test builds its projection from.
inline constexpr std::uint32_t kCellTestScaleMatrixAddress = 0x801030B0u;
// libgte helpers the collector calls: GetRotMatrix, SquareRoot0, the pitch angle, ScaleMatrix, MulMatrix, and the
// footprint edge rasterizer that fills the row tables.
inline constexpr std::uint32_t kReadRotationMatrixAddress = 0x800AF1C4u;
inline constexpr std::uint32_t kSquareRootAddress = 0x800A1E8Cu;
inline constexpr std::uint32_t kPitchAngleAddress = 0x800A4634u;
inline constexpr std::uint32_t kScaleMatrixAddress = 0x800A527Cu;
inline constexpr std::uint32_t kMultiplyMatrixAddress = 0x800A355Cu;
inline constexpr std::uint32_t kFootprintEdgeAddress = 0x80069500u;
// Fog table source words: near and far (16.16 depths), the start and end intensities and the bias.
inline constexpr std::uint32_t kFogNearAddress = 0x800F9234u;
inline constexpr std::uint32_t kFogFarAddress = 0x800F9238u;
inline constexpr std::uint32_t kFogStartAddress = 0x800F923Cu;
inline constexpr std::uint32_t kFogEndAddress = 0x800F9240u;
inline constexpr std::uint32_t kFogBiasAddress = 0x800F1588u;

// Saving (c12-decomp docs/saving.md). Mission_Load runs Mission_SavePrompt(point) before a mission whose level record
// names a save point (+0x3A), unless a load restores it. Save_BuildImage fills the save context's file buffer (+4,
// 0x3980 bytes from Heap_Alloc) with the 0x208-byte card header and the 0x170C-byte game state; Card_SyncResult(func,
// result) takes each finished card call, func 4 the write of the 0x1980-byte file from the write buffer (+8).
inline constexpr std::uint32_t kSavePromptAddress = 0x8005D438u;
inline constexpr std::uint32_t kSaveBuildImageAddress = 0x8005B134u;
inline constexpr std::uint32_t kSaveFreeBuffersAddress = 0x8005ADD8u;
inline constexpr std::uint32_t kCardSyncResultAddress = 0x8005AEA4u;
inline constexpr std::uint32_t kHeapAllocAddress = 0x8009BC40u;
inline constexpr std::uint32_t kHeapFreeAddress = 0x8009BC88u;
inline constexpr std::uint32_t kSaveContextNameAddress = 0x800BE0CCu;
inline constexpr std::uint32_t kSaveContextAddress = 0x800F05E8u;      // gp+0x9D8, 0 while no card screen is open
inline constexpr std::uint32_t kSavePromptActiveAddress = 0x800EFEBCu; // gp+0x2AC: a mission-start save
inline constexpr std::uint32_t kSavePromptPointAddress = 0x800EFEB8u;  // gp+0x2A8: the save point's name index
inline constexpr std::uint32_t kSaveContextBytes = 0x534u;
// SaveTerminal_Update, the running object (gp+0x9CC) a terminal: its record names the save point, its state holds the
// trigger's flags and whether the card screen opens this frame. The player is gp+0x9BC. A trigger is offered while it
// is the one the action button would use.
inline constexpr std::uint32_t kSaveTerminalUpdateAddress = 0x8009A684u;
inline constexpr std::uint32_t kCurrentObjectAddress = 0x800F05DCu;
inline constexpr std::uint32_t kPlayerPointerAddress = 0x800F05CCu;
inline constexpr std::uint32_t kObjectRecord = 0x10u;
inline constexpr std::uint32_t kObjectState = 0xBCu;
inline constexpr std::uint32_t kTerminalRecordPoint = 0x34u;
inline constexpr std::uint32_t kTerminalTriggerFlags = 0x18u;
inline constexpr std::uint32_t kTriggerOffered = 0x200u;
inline constexpr std::uint32_t kTerminalOpens = 0x44u;
inline constexpr std::uint32_t kSaveContextLoads = 0x8u;    // in its first word: opened to load
inline constexpr std::uint32_t kSaveContextLoaded = 0x200u; // there too: SaveScreen_Close goes into the loaded game
inline constexpr std::uint32_t kSaveContextFileBuffer = 0x4u;
inline constexpr std::uint32_t kSaveContextWriteBuffer = 0x8u;
inline constexpr std::uint32_t kSaveContextBuffers = 0x14u; // +4 to +0x10: the four buffer words Save_FreeBuffers frees
// The card screen: SaveScreen_Update runs once a frame while its context is there, SaveScreen_Close frees it. The first
// update sets the screen flags' bit 0 and holds the play; the close clears both. gp+0xBA8 takes how it was left.
inline constexpr std::uint32_t kSaveScreenUpdateAddress = 0x80059BD0u;
inline constexpr std::uint32_t kSaveScreenCloseAddress = 0x8005AAD8u;
inline constexpr std::uint32_t kScreenFlagsAddress = 0x800F151Cu;
inline constexpr std::uint32_t kScreenHoldsPlay = 0x1u;
inline constexpr std::uint32_t kPlayHeldAddress = 0x800F1B4Cu;
inline constexpr std::uint32_t kScreenResultAddress = 0x800F07B8u;
inline constexpr std::uint32_t kScreenLeft = 0x10u;
// Text: Text_Width(string, glyph widths, 0) and Text_Draw(style, string), the style {font, colour, x, y, shadow,
// camera}. The menu font's second word is its glyph table. A prompt is Prompt_Draw(place, text, 0, camera, 0, 0, 0).
inline constexpr std::uint32_t kTextWidthAddress = 0x800619C8u;
inline constexpr std::uint32_t kTextDrawAddress = 0x80061BB4u;
inline constexpr std::uint32_t kMenuFontAddress = 0x800CC4BCu;
inline constexpr std::uint32_t kPromptDrawAddress = 0x80093780u;
inline constexpr std::uint32_t kPromptBackAddress = 0x800D0A6Cu;
inline constexpr std::uint32_t kPromptAcceptAddress = 0x800D0A8Cu;
inline constexpr std::uint32_t kBackText = 0x15Bu;
inline constexpr std::uint32_t kSelectText = 0x16Au;
inline constexpr std::uint32_t kCardFuncWriteFile = 4u;
inline constexpr std::uint32_t kSaveFileBytes = 0x1980u;
inline constexpr std::uint32_t kSaveHeaderBytes = 0x208u;
inline constexpr std::uint32_t kSaveHeaderSumBytes = 0x204u;    // the header's byte sum is its word at +0x204
inline constexpr std::uint32_t kSaveStateAddress = 0x800F5EA0u; // its byte sum after the first word is that word
inline constexpr std::uint32_t kSaveStateBytes = 0x170Cu;
// The state's mission word; a save made at a mission's start has its top bit set and restores no position.
inline constexpr std::uint32_t kSaveStateMission = 0x14u;
inline constexpr std::uint32_t kSaveStateMissionStart = 0x80000000u;
// A loaded save: the card screen's load (0x8005AAD8) leaves the front end with scene state 7, which restores the state
// (0x800597E8) before Mission_Load, and leave request 6; the front end waits in its LOAD GAME state 5 meanwhile.
inline constexpr std::uint32_t kSceneStateLoadedGame = 7u;
inline constexpr std::uint32_t kLeaveLoadedGame = 6u;
inline constexpr std::uint32_t kFrontEndStateLoadGame = 5u;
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
// The front end's OPTIONS menu, of the same kind: CONTROLLER, SOUND, SCREEN SETUP. Accept takes the item's next state
// (state 6 is this menu itself) with a click; Up and Down play kMenuMoveSoundAddress.
inline constexpr std::uint32_t kFrontEndStateOptions = 6u;
inline constexpr std::uint32_t kFrontEndOptionsMenu = 0x3188u;
inline constexpr std::uint32_t kRetailOptionsMenuCount = 3u;
// The front end's menu draw (menu, column): its backing tile is the first packet it takes, from y 0x97, and its rows go
// down from the text cursor's y, 11 a row, which it leaves at the menu's top.
inline constexpr std::uint32_t kFrontEndMenuDraw = 0x1FA0u;
inline constexpr std::uint32_t kFrontEndMenuTop = 0x360Au;
inline constexpr std::uint32_t kFrontEndTextY = 0x361Au;
inline constexpr std::uint32_t kMenuBackingY = 0xEu;
inline constexpr std::int32_t kMenuRowHeight = 11;
// Sound_Play(sound, 0, 0, 0, 0), the fifth argument on the stack.
inline constexpr std::uint32_t kSoundPlayAddress = 0x8005F700u;
inline constexpr std::uint32_t kMenuMoveSoundAddress = 0x800D2DA4u;
inline constexpr std::uint32_t kMenuAcceptSoundAddress = 0x800D2DC0u;
inline constexpr std::uint32_t kRetailMainMenuCount = 3u;
inline constexpr std::uint32_t kLoadGameText = 0x157u;
inline constexpr std::uint32_t kTextTableAddress = 0x800F1BC4u;

// VisorAim_Update, once a tick from the player's own update while the visor (mode 1, held on kControlVisorAction) or a
// mounted view (mode 2) is up: turns the view by half the crosshair's angle off the centre. Its state: mode, pitch and
// yaw (u16 each, 4096 a turn), the player object, the hum's sound handle, the crosshair's column and row, its unit
// vector (4.12), the pitch and yaw rates (words) and the crosshair's d-pad speeds. The angles come from the crosshair
// scaled to the camera's depth range, read as a signed half word. The pitch is held to kVisorPitchLimit either way.
inline constexpr std::uint32_t kVisorAimUpdateAddress = 0x800364A8u;
inline constexpr std::uint32_t kVisorModeAddress = 0x800F14B8u;
inline constexpr std::uint16_t kVisorModeWorn = 1u;
inline constexpr std::uint32_t kVisorPitchAddress = 0x800F14BAu;
inline constexpr std::uint32_t kVisorYawAddress = 0x800F14BCu;
inline constexpr std::uint32_t kVisorPlayerAddress = 0x800F14C8u;
inline constexpr std::uint32_t kVisorSoundAddress = 0x800F14F0u;
inline constexpr std::uint32_t kNoSound = 0xFFFFFFFFu;
inline constexpr std::uint32_t kVisorCrosshairAddress = 0x800F14FCu;
inline constexpr std::int32_t kVisorCentreX = 0x100;
inline constexpr std::int32_t kVisorCentreY = 0x78;
inline constexpr std::uint32_t kVisorDirectionAddress = 0x800F1500u;
inline constexpr std::uint32_t kVisorPitchRateAddress = 0x800F1508u;
inline constexpr std::uint32_t kVisorYawRateAddress = 0x800F150Cu;
inline constexpr std::uint32_t kVisorCrosshairSpeedAddress = 0x800F1518u;
inline constexpr double kVisorPitchLimit = 0x31C;
inline constexpr std::uint32_t kVisorSoundUpdateAddress = 0x8006151Cu; // (handle, 0, 1)
inline constexpr std::uint32_t kVisorTickEndAddress = 0x8006C674u;
inline constexpr std::uint32_t kControlVisorAction = 0x1Cu;
inline constexpr std::uint32_t kButtonTakenByVisor = 4u;
// The active pad's port (u16), its mode (u16, bit 6 while its sticks report) and each port's stick bytes (left x, y,
// right x, y).
inline constexpr std::uint32_t kPadPortAddress = 0x800F1B54u;
inline constexpr std::uint32_t kPadModeAddress = 0x800F1B56u;
inline constexpr std::uint16_t kPadModeAnalog = 0x40u;
inline constexpr std::uint32_t kPadSticksAddress = 0x80102F0Cu;
inline constexpr std::uint32_t kPadStateStride = 0x30u;
// The four direction actions, each with the kButtonFlags and kButtonTaken words of the control table's records.
inline constexpr std::uint32_t kAimUpActionAddress = 0x800CCD3Cu;
inline constexpr std::uint32_t kAimDownActionAddress = 0x800CCD5Cu;
inline constexpr std::uint32_t kAimLeftActionAddress = 0x800CCD7Cu;
inline constexpr std::uint32_t kAimRightActionAddress = 0x800CCD9Cu;
// The player object's body record, its yaw and the flag that it was turned; its actor's flags; its class's eye height.
inline constexpr std::uint32_t kObjectBody = 0x9Cu;
inline constexpr std::uint32_t kBodyYaw = 0x1Au;
inline constexpr std::uint32_t kBodyTurned = 0x4u;
inline constexpr std::uint32_t kObjectActor = 0xB0u;
inline constexpr std::uint32_t kActorFlags = 0x10u;
inline constexpr std::uint32_t kActorCrouched = 0x40000000u;
inline constexpr std::uint32_t kClassEyeHeight = 0x44u;
// A MATRIX's translation words.
inline constexpr std::uint32_t kMatrixTranslation = 0x14u;

} // namespace c12
