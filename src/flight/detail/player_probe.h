#pragma once
#include <map>
#include "flight/actuators.h"
#include "flight/controller.h"
#include "flight/detail/environment.h"
#include "flight/player.h"

namespace flanker::flight::detail {

struct player_snapshot {
  int32_t tick{0};
  controls input;
  controller automatic;
  actuators animation;
  player_state aircraft;
  std::map<uint32_t, bytes> blocks;
  std::vector<simulation_event> events;
};

/// Diagnostic boundary for comparing the integrated player with original state captures.
struct player_probe {
  static player_snapshot snapshot(player const &player);
};

} // namespace flanker::flight::detail
