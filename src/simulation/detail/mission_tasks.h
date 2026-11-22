#pragma once
#include "resources/mission.h"
#include "resources/shape.h"
#include "simulation/detail/world_state.h"

namespace flanker::simulation::detail {

class mission_tasks {
public:
  explicit mission_tasks(world_state &world) : e{world} {}
  std::function<uint16_t(uint16_t)> random;
  std::function<void(uint32_t, uint32_t)> schedule;
  std::function<void(uint16_t)> fail_systems;
  std::function<void(uint32_t, vector3i const &, int32_t, uint16_t, uint16_t)> select_target;
  std::function<void(vector3i const &, uint8_t)> record_target;
  void load_failure(uint32_t task, std::span<uint8_t const> payload);
  void load_target(uint32_t task, std::span<uint8_t const> payload);
  uint32_t failure(uint32_t task);
  uint32_t target(uint32_t task);
private:
  world_state &e;
};
} // namespace flanker::simulation::detail
