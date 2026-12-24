#include "title/game_options.h"

#include "facts/title_facts.h"

#include "config_var.h"
#include "core.h"
#include "guest_call.h"

#include <lucent/log.h>

namespace c12 {
namespace {

// The game starts at 71, 63 and 56 percent.
psx::config::Var<long> cvMusic("PSXPORT_C12_MUSIC", 70, psx::config::kSaved);
psx::config::Var<long> cvSpeech("PSXPORT_C12_SPEECH", 65, psx::config::kSaved);
psx::config::Var<long> cvEffects("PSXPORT_C12_EFFECTS", 55, psx::config::kSaved);
psx::config::Var<long> cvSpeakers("PSXPORT_C12_SPEAKERS", 0, psx::config::kSaved);
psx::config::Var<long> cvBrightness("PSXPORT_C12_BRIGHTNESS", 0, psx::config::kSaved);
const psx::config::Registration kRegistration{cvMusic, cvSpeech, cvEffects, cvSpeakers, cvBrightness};

constexpr psx::config::SteppedRange kPercent{.min = 0, .max = 100, .step = 5};
constexpr long kBrightnessStep = 0x200;

constexpr std::array<const char *, 2> kSpeakers{"Stereo", "Mono"};

std::uint32_t scaled(const psx::config::Var<long> &volume, std::uint32_t full) {
  return static_cast<std::uint32_t>(kPercent.clamp(volume.get())) * full / static_cast<std::uint32_t>(kPercent.max);
}

// The game waits inside its VSync: the call leaves its registers as they were.
void call(Core &core, std::uint32_t function, std::uint32_t argument = 0) {
  const R3000 resume = core;
  psx::cpu::callGuestNow(core, "c12::followGameOptions", function, argument);
  static_cast<R3000 &>(core) = resume;
}

void followVolumes(Core &core) {
  const std::uint32_t music = scaled(cvMusic, kStreamVolumeFull);
  const std::uint32_t speech = scaled(cvSpeech, kStreamVolumeFull);
  const std::uint32_t effects = scaled(cvEffects, kEffectsVolumeFull);
  if (core.mem_r16(kEffectsVolumeAddress) != effects) {
    core.mem_w16(kEffectsVolumeAddress, static_cast<std::uint16_t>(effects));
    core.mem_w16(kEffectsVolumeNowAddress, static_cast<std::uint16_t>(effects));
  }
  if (core.mem_r32(kMusicVolumeAddress) == music && core.mem_r32(kSpeechVolumeAddress) == speech) {
    return;
  }
  core.mem_w32(kMusicVolumeAddress, music);
  core.mem_w32(kMusicVolumeNowAddress, music);
  core.mem_w32(kSpeechVolumeAddress, speech);
  const std::uint32_t stream = core.mem_r32(kStreamFlagsAddress);
  if ((stream & kStreamPlaying) != 0u) {
    call(core,
         kStreamSetVolumeAddress,
         (stream & kStreamSpeech) != 0u ? speech : music * core.mem_r16(kStreamTrackLevelAddress) >> 12U);
  }
}

void followSpeakers(Core &core) {
  const bool mono = cvSpeakers.get() != 0;
  const std::uint32_t flags = core.mem_r32(kOptionFlagsAddress);
  if (((flags & kOptionMono) != 0u) == mono) {
    return;
  }
  core.mem_w32(kOptionFlagsAddress, mono ? flags | kOptionMono : flags & ~kOptionMono);
  const std::uint32_t output = core.mem_r32(kStreamOutputAddress);
  core.mem_w32(kStreamOutputAddress, mono ? output & ~kStreamStereo : output | kStreamStereo);
  call(core, mono ? kSoundSetMonoAddress : kSoundSetStereoAddress);
}

// A mission builds its fog table from the bias as it loads; a change in play builds it again.
void followBrightness(Core &core, bool inMission) {
  const auto bias = static_cast<std::uint16_t>(cvBrightness.get() * kBrightnessStep);
  if (core.mem_r16(kFogBiasAddress) == bias) {
    return;
  }
  core.mem_w16(kFogBiasAddress, bias);
  if (inMission) {
    call(core, kFogBuildTableAddress);
  }
}

} // namespace

std::array<psx::game::TitleIntSetting, 5> gameOptionSettings() {
  return {{
      {.id = "music", .label = "Music", .unit = "%", .var = &cvMusic, .range = kPercent},
      {.id = "speech", .label = "Speech", .unit = "%", .var = &cvSpeech, .range = kPercent},
      {.id = "effects", .label = "Effects", .unit = "%", .var = &cvEffects, .range = kPercent},
      {.id = "speakers",
       .label = "Speakers",
       .unit = "",
       .var = &cvSpeakers,
       .range = {.min = 0, .max = 1, .step = 1},
       .labels = kSpeakers},
      {.id = "brightness",
       .label = "Brightness",
       .unit = "",
       .var = &cvBrightness,
       .range = {.min = -6, .max = 10, .step = 1}},
  }};
}

void followGameOptions(Core &core) {
  const std::uint32_t scene = core.mem_r32(kSceneStateAddress);
  const bool inMission = scene == kSceneStateRunning && core.pc == kFrameLoopVSyncReturn;
  const bool inFrontEnd =
      scene == kSceneStateFrontEnd && core.pc == core.mem_r32(kModuleSlotAddress) + kFrontEndFrameVSyncReturn;
  if (!inMission && !inFrontEnd) {
    return;
  }
  followVolumes(core);
  followSpeakers(core);
  followBrightness(core, inMission);
}

} // namespace c12
