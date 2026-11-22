#pragma once
#include "audio/mixer.h"
#include "io/address_space.h"

namespace flanker::simulation {
struct runtime_event;
}

namespace flanker::audio {

/// Shared mission-to-audio path for host playback and deterministic native checks.
/// The caller serialises update/render when using an asynchronous audio device.
class mission_audio {
public:
  explicit mission_audio(game_data const &data, int options = 0);
  void update(address_space &world, std::span<simulation::runtime_event const> events, bool paused);
  void render(std::span<uint8_t> output);
  void options(int mode);
  int options() const {
    return preferred_options;
  }
  uint64_t mixed_blocks() const {
    return blocks;
  }
  mixer const &mixing_state() const {
    return mix;
  }
private:
  void apply_options();
  mixer mix;
  mix_state input;
  std::array<uint8_t, 4096> block{};
  size_t cursor{4096};
  uint32_t identity{0};
  uint64_t blocks{0};
  int preferred_options{0};
};

} // namespace flanker::audio
