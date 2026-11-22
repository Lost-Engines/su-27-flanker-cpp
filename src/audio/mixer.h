#pragma once
#include <optional>
#include "resources/game_data.h"

namespace flanker::audio {

bytes normalise(std::span<uint8_t const> sample);
std::array<uint8_t, 256> gain_table(int32_t gain);
bytes resample(std::span<uint8_t const> sample, size_t length);

struct voice {
  uint32_t sample{0};
  size_t cursor{0};
  int32_t shift{0};
  int32_t delay{0};
};
struct mix_state {
  int32_t running{1};
  int32_t time_scale{1};
  uint16_t options{0};
  int32_t health{1};
  int32_t left{0};
  int32_t right{0};
  uint16_t warnings{0};
};
using sample_bank = std::map<uint32_t, bytes>;
using curve = std::vector<std::array<int16_t, 2>>;

class mixer {
public:
  mixer(sample_bank samples, curve pitch, curve gain);
  explicit mixer(game_data const &data);
  void request(uint32_t sample, int32_t shift);
  void mix(uint32_t identity, std::span<uint8_t> output, mix_state const &state);
  void cycle_options();
  sample_bank samples;
  std::array<std::optional<voice>, 5> loops;
  std::vector<voice> queue;
  uint32_t flags{7};
  uint32_t requested{0};
  uint32_t previous{0};
  int32_t delay{0};
  int32_t engine_average{0};
  uint32_t stops{0};
  uint32_t finished{0};
private:
  bytes original_engine;
  curve pitch;
  curve gain;
  bool update_engine(int32_t left, int32_t right);
  bool mix_voice(std::span<uint8_t> output, voice &source, bool loop);
};

} // namespace flanker::audio
