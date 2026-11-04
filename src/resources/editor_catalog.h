#pragma once
#include "resources/executable.h"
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
class editor_catalog {
public:
  explicit editor_catalog(std::filesystem::path const &directory);
  std::array<editor_aircraft,40> aircraft;
};
} // namespace flanker
