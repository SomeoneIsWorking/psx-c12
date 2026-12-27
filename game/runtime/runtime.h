#pragma once

#include "debug/debug_menu.h"
#include "game_runtime.h"
#include "stock_dma_callbacks.h"
#include "stock_libcd.h"
#include "stock_vsync.h"
#include "widescreen/widescreen_policy.h"

namespace c12 {

// Runs the guest startup unmodified from the executable entry; FrameDriver owns each field.
class Runtime final : public psx::game::GameRuntime {
public:
  Runtime();
  void registerOverrides(Game &game) override;
  std::unique_ptr<psx::game::TitleSessionState> createSession(Game &game) override;
  std::unique_ptr<psx::game::FrameDriver> createFrameDriver(Game &game) override;
  GuestAddressRange guestCodeModuleWindow() const override;
  std::optional<psx::gpu::PacketPoolExtent> packetPool(Core &core) const override;
  const psx::present::GuestWidescreenProjection *guestWidescreenProjection() const override;
  void reportRun(Core &core) const override;
  const psx::game::HostIdentity *hostIdentity() const override;
  bool autosaves() const override {
    return true;
  }
  bool quickSaves() const override {
    return true;
  }
  bool interpolates() const override {
    return true;
  }
  // The pad driver decodes a DualShock's analog packet (ID 0x73: FUN_800A1370), and its sticks drive the camera and
  // movement; the right-stick camera setting is that controller's analog mode.
  bool analogPad() const override;
  // StickCamera and VisorAim read the mouse.
  psx::input::CameraStickAxes cameraStickAxes() const override {
    return psx::input::CameraStickAxes::TurnAndTilt;
  }
  bool mouseLook() const override {
    return true;
  }
  psx::input::KeyLayout keyLayout() const override;
  const psx::ui::MenuSkin *menuSkin() const override;
  psx::input::TouchLayout touchLayout() const override;
  std::uint32_t touchButtonsShown(Core &core) const override;
  psx::input::EscapeStep escapeStep(Core &core) const override;
  bool skippable(Core &core) const override;
  std::span<const psx::present::OutlineFont> outlineFonts(Core &core) const override;
  const psx::present::OutlineGlyphs *outlineGlyphs(Core &core) const override;
  psx::present::ReplayFrame *replayFrame(Core &core) override;
  std::span<const psx::game::TitleIntSetting> titleIntSettings() const override;
  const psx::game::TitleDebugMenu &debugMenu() const override {
    return debugMenu_;
  }

private:
  psx::hle::StockVSync vsync_;
  psx::hle::StockDmaCallbacks dmaCallbacks_;
  psx::cd::GuestInterruptLibcd libcd_;
  WidescreenPolicy widescreenPolicy_;
  DebugMenu debugMenu_;
};

} // namespace c12
