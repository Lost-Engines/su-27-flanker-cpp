#pragma once
#include "math/fixed.h"
#include "resources/editor_catalog.h"

namespace flanker::editor {
struct route_validation {
  int16_t selected{0};
  bool airport_moved{false};
  uint16_t map_invalidations{0};
};
// Original editor 0x416fd0; positions use 32 units per metre.
route_validation validate_route(aircraft_definition &aircraft, aircraft_limits const &limits,
                                std::span<vector3i const, 6> airports, int16_t selected = 0);
} // namespace flanker::editor
