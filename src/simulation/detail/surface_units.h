#pragma once
#include "simulation/detail/scenery.h"
#include "simulation/detail/surface_sensors.h"
#include "simulation/detail/surface_weapons.h"

namespace flanker::simulation::detail {

void place_surface(world_state &world, uint32_t actor, std::span<uint8_t const> descriptor, sine_table const &sine);
void construct_surface_base(world_state &world, scenery_store &scenery, uint32_t actor,
  uint32_t definition, int32_t skill, std::span<uint8_t const> descriptor);

/// Self-contained SAMs, anti-aircraft guns and ships with their own mounts.
class surface_unit {
public:
  surface_unit(world_state &world, uint32_t actor, sine_table const &sine, scenery_store &scenery,
    surface_sensors &sensors, surface_weapons &weapons)
    : e{world},
      a{actor},
      sine{sine},
      scenery{scenery},
      sensors{sensors},
      weapons{weapons} {}
  void initialise(uint32_t definition, std::span<uint8_t const> descriptor);
  void begin_channels();
  uint32_t next_channel();
  uint32_t current_tracker() const;
  void scan_and_assign();
  int choose_mount(uint32_t slot, uint32_t tracker) const;
  int32_t tick();
private:
  world_state &e;
  uint32_t a;
  sine_table const &sine;
  scenery_store &scenery;
  surface_sensors &sensors;
  surface_weapons &weapons;
  int mounts() const;
  int trackers() const;
  uint32_t mount(int index) const;
  uint32_t tracker(int index) const;
};

} // namespace flanker::simulation::detail
