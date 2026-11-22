#pragma once
#include <memory>
#include "simulation/mission_runtime.h"

namespace flanker {

/// Native 11,025-Hz unsigned mono blocks, converted by the host audio backend.
class audio_output {
public:
  explicit audio_output(game_data const &data, bool null_device = false, int options = 0);
  uint64_t mixed_blocks() const;
  void options(int mode);
  int options() const;
  ~audio_output();
  audio_output(audio_output const &) = delete;
  audio_output &operator=(audio_output const &) = delete;
  void update(simulation::mission_runtime &mission, std::span<simulation::runtime_event const> events, bool paused);
private:
  struct implementation;
  std::unique_ptr<implementation> state;
};

} // namespace flanker
