#pragma once
#include "math/attitude.h"
#include "simulation/detail/world_state.h"

namespace flanker::simulation::detail {

using contact_recorder = std::function<void(int16_t, uint8_t)>;
void report_shared_contact(world_state &world, angle_table const &angles, uint32_t country,
  uint32_t target, uint16_t flags, contact_recorder const &record);

int32_t expire_shared_contacts(world_state &world, angle_table const &angles, uint32_t country, contact_recorder const &record);

} // namespace flanker::simulation::detail
