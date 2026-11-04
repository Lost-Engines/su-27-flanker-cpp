#pragma once
#include "simulation/detail/ground_collision.h"

namespace flanker::simulation::detail {

class collision_schedule {
public:
  collision_schedule(world_state &world, flight::terrain_queries const &terrain);
  /// Return zero for immediate scenery contact, otherwise the next query interval.
  std::function<int32_t(uint32_t actor, int32_t radius, bool skip_decorative)> scenery;
  /// Original result: 0 clear, 1 terrain, 2 scenery, 4 another moving object.
  int32_t step(uint32_t actor, uint32_t counters);
private:
  world_state &e;
  flight::terrain_queries const &terrain;
};

} // namespace flanker::simulation::detail
