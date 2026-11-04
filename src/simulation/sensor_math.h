#pragma once
#include "math/attitude.h"

namespace flanker::simulation {

int32_t infrared_range(vector3s const &forward, vector3s const &direction);
int32_t radar_range(vector3s const &forward, vector3s const &direction, int16_t extent, int32_t base_range, uint8_t ecm, bool ignore_ecm = false);

} // namespace flanker::simulation
