#include "runtime/runtime.h"

#include "camera/stick_camera.h"
#include "camera/visor_aim.h"
#include "cd/cd_command_completion.h"
#include "collision/floor_probe.h"
#include "facts/title_facts.h"
#include "frame/frame_driver.h"
#include "frontend/options_menu.h"
#include "render/bounds_screen_test.h"
#include "render/camera_depth.h"
#include "render/cell_collector.h"
#include "render/hud_anchor.h"
#include "render/static_screen.h"
#include "render/view_frustum.h"
#include "render/visor_frame.h"
#include "render/world_depth.h"
#include "render/world_mesh_pass.h"
#include "runtime/controls.h"
#include "runtime/pad_scan.h"
#include "runtime/session.h"
#include "shooter/target_marks.h"
#include "save/save_list.h"
#include "save/stage_autosave.h"
#include "title/enhancements.h"

#include "c12_menu_skin.h"
#include "core.h"
#include "game.h"

#include <lucent/log.h>

namespace c12 {
namespace {

// The card, its autosave copies and the settings live in the OS user-data folder under this name.
constexpr psx::game::HostIdentity kHostIdentity{.userDataName = "c12"};

} // namespace

// CdRead lands at once and CdReadSync finds nothing left, so no load waits in CdReady; CdReadySync is the
// title's own completion owner (cd_command_completion).
Runtime::Runtime()
    : vsync_({.entry = kVSyncAddress, .queryCounter = kVSyncQueryCounterAddress}),
      dmaCallbacks_(kDmaCallbackTableAddress),
      libcd_({.read = kCdReadAddress, .readSync = kCdReadSyncAddress, .command = kCdCommandAddress},
             {.lastPositionAddress = kCdLastPositionAddress, .lastModeAddress = kCdLastModeAddress},
             kCdReadyCallbackSlotAddress,
             {.status = kCdReadyStatus}) {
  applyPictureDefaults();
}

void Runtime::registerOverrides(Game &game) {
  vsync_.bind(game);
  dmaCallbacks_.bind(game);
  libcd_.bind(game);
  installTitleOverrides(game);
  installViewFrustumOverride(game);
  installCellCollectorOverride(game);
  installWorldMeshPassOverride(game);
  installBoundsScreenTestOverrides(game);
  installCameraDepthOverrides(game);
  installWorldDepth(game);
  installFloorProbe(game);
  installStaticScreen(game);
  VisorFrame::registerOverrides(game);
  installHudAnchor(game);
  installPadScan(game);
  ShooterMode::registerOverrides(game);
  TargetMarks::registerOverrides(game);
  StickCamera::registerOverrides(game);
  VisorAim::registerOverrides(game);
  DrawReplay::registerOverrides(game);
  StageAutosave::registerOverrides(game);
  SaveList::registerOverrides(game);
  OptionsMenu::registerOverrides(game);
}

psx::present::ReplayFrame *Runtime::replayFrame(Core &core) {
  return &drawReplay(core).frame();
}

std::unique_ptr<psx::game::TitleSessionState> Runtime::createSession(Game &) {
  return std::make_unique<Session>();
}

std::unique_ptr<psx::game::FrameDriver> Runtime::createFrameDriver(Game &game) {
  return std::make_unique<FrameDriver>(game);
}

GuestAddressRange Runtime::guestCodeModuleWindow() const {
  return kGuestCodeModuleWindow;
}

std::optional<psx::gpu::PacketPoolExtent> Runtime::packetPool(Core &core) const {
  return kPacketPoolWindows.extent(core);
}

const psx::present::GuestWidescreenProjection *Runtime::guestWidescreenProjection() const {
  return &widescreenPolicy_;
}

void Runtime::reportRun(Core &core) const {
  const auto *driver = core.game != nullptr ? core.game->frameDriverIf<FrameDriver>() : nullptr;
  if (driver == nullptr) {
    return;
  }
  lucent::info(
      "c12.fields", "presented {} field(s) across {} guest VSync boundar(ies)", driver->fields(), driver->boundaries());
}

const psx::game::HostIdentity *Runtime::hostIdentity() const {
  return &kHostIdentity;
}

bool Runtime::analogPad() const {
  return rightStickCameraOn() || shooterModeOn();
}

psx::input::KeyLayout Runtime::keyLayout() const {
  return c12::keyLayout();
}

const psx::ui::MenuSkin *Runtime::menuSkin() const {
  return &c12_menu::skin;
}

psx::input::TouchLayout Runtime::touchLayout() const {
  return c12::touchLayout();
}

std::uint32_t Runtime::touchButtonsShown(Core &core) const {
  return c12::touchButtonsShown(core);
}

psx::input::EscapeStep Runtime::escapeStep(Core &core) const {
  return c12::escapeStep(core);
}

bool Runtime::skippable(Core &core) const {
  return c12::skippable(core);
}

std::span<const psx::present::OutlineFont> Runtime::outlineFonts(Core &core) const {
  return promptIcons(core).fonts(core);
}

const psx::present::OutlineGlyphs *Runtime::outlineGlyphs(Core &core) const {
  return &promptIcons(core);
}

std::span<const psx::game::TitleIntSetting> Runtime::titleIntSettings() const {
  return c12::titleIntSettings();
}

} // namespace c12
