#include "sensor_math.h"
#include <algorithm>
#include <cstdlib>

namespace flanker::simulation {

int32_t infrared_range(vector3s const &forward, vector3s const &direction) {
  int32_t const cosine{dot14(direction, forward)};
  return shift_left(narrow16(narrow16((cosine >> 1) + 16384) * 3750 >> 14), 8);
}

int32_t radar_range(vector3s const &forward, vector3s const &direction, int16_t const extent, int32_t const base_range, uint8_t const ecm, bool const ignore_ecm) {
  int32_t const size{extent >> 5};
  int32_t const category{size <= 10 ? 10 : size < 25 ? 20 : size < 35 ? 25 : 45};
  int16_t const cosine{narrow16(-dot14(forward, direction))};
  int16_t factor{narrow16((16384 - (std::abs(int{cosine}) >> 1)) * ((cosine >> 4) + 16384) >> 14)};
  factor = narrow16((factor * category >> 13) & ~1);
  if(!ignore_ecm) {
    factor = narrow16(factor - (ecm & 63) * 2);
  }
  factor = std::min<int16_t>(45, factor);
  return divide(narrow32(int64_t{factor} * base_range), 45);
}

} // namespace flanker::simulation
