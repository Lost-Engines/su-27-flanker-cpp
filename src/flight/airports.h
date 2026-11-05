#pragma once
#include <array>
#include <cstdint>
#include "math/fixed.h"
#include "resources/data_tables.h"

namespace flanker::flight {

struct airport {
  uint32_t identifier{0};
  vector3i centre{};
  int32_t half_length{0};
  int16_t heading{0};
  vector3i runway_start(sine_table const &table) const;
  bool outside(vector3i const &position) const;
};

class airports {
public:
  explicit airports(data_tables const &image);
  airport const &nearest(vector3i const &position) const;
  airport const *find(uint32_t identifier) const;
  airport const *landing_surface(vector3i const &position) const;
  std::array<airport, 6> entries;
};

} // namespace flanker::flight
