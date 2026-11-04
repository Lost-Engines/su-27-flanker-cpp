#pragma once
#include "flight/detail/environment.h"
#include "io/state_record.h"

namespace flanker::flight::detail {

uint32_t build_approach(environment &values, uint32_t airport);
void initialise_navigation(state_record navigation, environment &values);
void next_navigation_mode(state_record navigation, environment &values);
void altitude_guidance(state_record navigation, environment &values);
void heading_guidance(state_record navigation, environment &values);
void localiser_guidance(state_record navigation, environment &values);
void waypoint_geometry(state_record navigation, environment &values, vector3i const &position);
void update_navigation(state_record navigation, environment &values);

} // namespace flanker::flight::detail
