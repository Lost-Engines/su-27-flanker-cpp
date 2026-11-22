#pragma once
#include "simulation/detail/world_state.h"

namespace flanker::simulation::detail {

// Original pre-draw pass, separate from simulation updates and camera selection.
void prepare_presentation(world_state &world, int16_t milliseconds = 0);
void animate_parameters(std::array<int16_t, 128> &parameters, uint32_t tick);

} // namespace flanker::simulation::detail
