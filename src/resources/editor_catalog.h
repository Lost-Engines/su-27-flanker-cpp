#pragma once
#include "resources/data_tables.h"
#include "resources/mission.h"

namespace flanker {
struct aircraft_limits {
  uint16_t minimum_speed{}, cruising_speed{}, maximum_speed{}, maximum_mach{};
  uint16_t minimum_altitude{}, cruising_altitude{}, maximum_altitude{};
};
struct payload_preset {
  std::string name;
  uint16_t sorties{}, defaults{};
  std::vector<std::array<uint16_t,2>> payloads;
};
struct editor_aircraft {
  std::string name;
  aircraft_limits limits;
  uint16_t sorties{};
  uint32_t fuel_capacity{};
  std::vector<payload_preset> presets;
};
struct editor_object {
  uint16_t type{},symbol{};
  uint8_t flags{},affiliation{};
  uint32_t detection{},threat{};
  std::string name;
};
class editor_catalog {
public:
  explicit editor_catalog(data_tables const &image);
  std::array<editor_aircraft,40> aircraft;
  std::array<editor_object,363> objects;
};
} // namespace flanker
