#pragma once
#include "resources/mission.h"
#include "simulation/detail/world_state.h"

namespace flanker::simulation::detail {
// Original writers update cached descriptors while exporting the tactical state.
mission_record save_aircraft(world_state &world, uint32_t actor);
mission_record save_launch(world_state const &world, uint32_t task);
mission_record save_failure(world_state const &world, uint32_t task);
std::vector<mission_record> save_actors(world_state &world);
std::vector<mission_record> save_tasks(world_state const &world);
}
