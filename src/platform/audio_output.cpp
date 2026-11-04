#include "audio_output.h"
#include <algorithm>
#include <mutex>
#include <miniaudio.h>
#include "audio/mixer.h"

namespace flanker {

struct audio_output::implementation {
  audio::mixer mixer;
  audio::mix_state input;
  std::mutex mutex;
  std::array<uint8_t,4096> block;
  size_t cursor{4096};
  uint32_t identity{0};
  uint64_t blocks{0};
  ma_device device{};
  bool initialised{false};
  bool failed{false};
  int preferred_options{0};
  void apply_options() { mixer.flags = (mixer.flags & ~3U) | (preferred_options == 0 ? 3U : preferred_options == 1 ? 1U : 0U); }
  explicit implementation(game_data const &data, bool null_device) : mixer{data} {
    input.running = 0;
    auto config{ma_device_config_init(ma_device_type_playback)};
    config.playback.format = ma_format_u8; config.playback.channels = 1; config.sampleRate = 11025;
    config.pUserData = this;
    config.dataCallback = [](ma_device *device,void *output,void const *,ma_uint32 frames) {
      auto &self{*static_cast<implementation *>(device->pUserData)};
      auto buffer{std::span{static_cast<uint8_t *>(output),static_cast<size_t>(frames)}};
      std::lock_guard lock{self.mutex};
      try {
        if(self.failed) { std::ranges::fill(buffer,128); return; }
        while(!buffer.empty()) {
          if(self.cursor == self.block.size()) {
            self.identity = self.identity % 4 + 1; self.block.fill(128); self.mixer.mix(self.identity,self.block,self.input); ++self.blocks; self.cursor = 0;
          }
          auto const n{std::min(buffer.size(),self.block.size()-self.cursor)};
          std::copy_n(self.block.begin()+static_cast<ptrdiff_t>(self.cursor),n,buffer.begin()); self.cursor += n; buffer = buffer.subspan(n);
        }
      } catch(...) { self.failed = true; std::ranges::fill(buffer,128); }
    };
    ma_backend const backend{ma_backend_null};
    auto const result{null_device ? ma_device_init_ex(&backend,1,nullptr,&config,&device) : ma_device_init(nullptr,&config,&device)};
    if(result != MA_SUCCESS) { throw std::runtime_error{std::string{"cannot open sound device: "}+ma_result_description(result)}; }
    initialised = true;
  }
  ~implementation() { if(initialised) { ma_device_uninit(&device); } }
};

audio_output::audio_output(game_data const &data, bool null_device,int options) : state{std::make_unique<implementation>(data,null_device)} {
  state->preferred_options = std::clamp(options,0,2); state->apply_options();
  auto const result{ma_device_start(&state->device)};
  if(result != MA_SUCCESS) { throw std::runtime_error{std::string{"cannot start sound device: "}+ma_result_description(result)}; }
}
audio_output::~audio_output() = default;
void audio_output::options(int mode) { std::lock_guard lock{state->mutex}; state->preferred_options = std::clamp(mode,0,2); state->apply_options(); }
int audio_output::options() const { std::lock_guard lock{state->mutex}; return state->preferred_options; }
uint64_t audio_output::mixed_blocks() const { std::lock_guard lock{state->mutex}; return state->blocks; }
void audio_output::update(simulation::mission_runtime &mission,std::span<simulation::runtime_event const> events,bool paused) {
  auto &s{*state}; std::lock_guard lock{s.mutex};
  if(s.failed) { throw format_error{"audio mixer failed in the playback callback"}; }
  auto &world{mission.presentation_state()};
  s.input = {world.get(0x462428),paused ? 0 : world.get<int16_t>(0x462ba8),world.get<uint16_t>(0x463820),world.get(0x481dd3),world.get(0x463c84),world.get(0x463c88),world.get<uint16_t>(0x481d3c)};
  for(auto const &event : events) {
    using kind = simulation::runtime_event::kind;
    if(event.type == kind::sound) { s.mixer.request(static_cast<uint32_t>(event.values[0]),event.values[1]); }
    else if(event.type == kind::sound_start) { s.apply_options(); }
    else if(event.type == kind::settings && event.values[0] == 0) { s.mixer.cycle_options(); s.preferred_options = (s.mixer.flags & 2) ? 0 : (s.mixer.flags & 1) ? 1 : 2; }
  }
  world.put<uint32_t>(0x462cc0,s.mixer.flags);
}

} // namespace flanker
