#pragma once
#include "flight/terrain_queries.h"
#include "simulation/detail/world_state.h"

namespace flanker::simulation::detail {

/// Ground branch of the original scheduler. Object queries must not be due.
bool ground_collision_step(world_state &world, uint32_t actor, flight::terrain_queries const &terrain, uint32_t counters = 0);

} // namespace flanker::simulation::detail
