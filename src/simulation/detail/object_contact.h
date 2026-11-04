#pragma once
#include "resources/shape.h"
#include "simulation/detail/world_state.h"

namespace flanker::simulation::detail {

int32_t box_sweep(vector3s const &extents, vector3i const &start, vector3i const &end);
/// Relative eight-tick box sweep; zero is contact during the current tick.
int32_t oriented_contact(world_state &world, uint32_t actor, uint32_t target);

} // namespace flanker::simulation::detail
