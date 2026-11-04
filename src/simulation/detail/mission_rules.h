#pragma once
#include "simulation/detail/world_state.h"

namespace flanker::simulation::detail {
// Mission header is already present at 0x482360. File recording and the host
// clock deadline are separate interfaces; all simulation rules are initialised.
void initialise_mission_rules(world_state &world);
}
