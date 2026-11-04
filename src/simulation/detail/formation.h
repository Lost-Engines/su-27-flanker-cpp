#pragma once
#include "simulation/detail/world_state.h"

namespace flanker::simulation::detail {

uint32_t formation_root(world_state const &world, uint32_t actor);
uint32_t formation_tail(world_state const &world, uint32_t actor);
uint32_t formation_follower(world_state const &world, uint32_t actor);
int32_t formation_depth(world_state const &world, uint32_t actor);
void leave_formation(world_state &world, uint32_t actor, int16_t target);
void detach_formation(world_state &world, uint32_t actor, int16_t target);
bool request_follower(world_state &world, uint32_t actor, int16_t event, int16_t value, std::function<void(actor_event const &)> const &deliver = {});

} // namespace flanker::simulation::detail
