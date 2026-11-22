#pragma once
#include "resources/mission.h"
#include "simulation/detail/scenery.h"

namespace flanker::simulation::detail {

/// Original saved blast areas, craters and destroyed mission objects.
class scenery_history {
public:
  scenery_history(world_state &world, scenery_store &placements, sine_table const &sine)
    : e{world},
      scenery{placements},
      sine{sine} {}
  uint32_t remember(uint16_t kind, std::span<uint8_t const> payload);
  void blast(vector3i const &position, int16_t power, int16_t radius, int32_t tick);
  void crater(int16_t model, vector3i const &position, int16_t heading, int32_t tick);
  void apply_blast(uint32_t record);
  void load(mission_record const &record);
  void restore_surface(std::span<uint8_t const> descriptor);
  std::vector<mission_record> records() const;
private:
  world_state &e;
  scenery_store &scenery;
  sine_table const &sine;
};

} // namespace flanker::simulation::detail
