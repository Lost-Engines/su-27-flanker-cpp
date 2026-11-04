#pragma once
#include "math/attitude.h"

namespace flanker::simulation {

struct bomb_estimate {
  int32_t ticks{0};
  std::array<vector3i, 2> impacts{};
  size_t count{1};
};

bomb_estimate predict_bomb(vector3i const &position, vector3s const &velocity, uint32_t flags);
std::pair<vector3s, int16_t> gun_lead(vector3i const &position, vector3s const &shooter_velocity, vector3i const &target_position, vector3s const &target_velocity, vector3s const &target_rates, uint32_t target_flags, int16_t muzzle_speed);

} // namespace flanker::simulation
