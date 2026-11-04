#pragma once
#include "simulation/detail/actor_reference.h"
#include "simulation/detail/surface_units.h"

namespace flanker::simulation::detail {

uint16_t surface_component_type(world_state const &world, uint32_t actor);
uint32_t surface_search_state(world_state const &world, uint32_t actor);
uint32_t surface_mount_state(world_state const &world, uint32_t actor);
void construct_surface_component(world_state &world, scenery_store &scenery, surface_sensors &sensors,
  surface_weapons &weapons, sine_table const &sine, uint32_t actor, uint32_t definition,
  std::span<uint8_t const> descriptor, bool controller);

/// Invisible controller joining separate search, tracking and launcher vehicles.
class surface_battery {
public:
  surface_battery(world_state &world, uint32_t actor, scenery_store &scenery, surface_sensors &sensors, surface_weapons &weapons);
  std::function<actor_reference(vector3i const &, int32_t, uint16_t, uint16_t)> nearest;
  std::function<std::vector<uint32_t>(vector3i const &, int32_t, uint16_t)> nearby;
  std::function<uint32_t(int16_t)> find_actor;
  void discover();
  void begin_channels();
  uint32_t next_channel();
  uint32_t current_tracker() const;
  void search_and_assign();
  int32_t tick();
private:
  world_state &e;
  uint32_t a;
  scenery_store &scenery;
  surface_sensors &sensors;
  surface_weapons &weapons;
  int launchers() const;
  int trackers() const;
  uint32_t launcher_reference(int index) const;
  uint32_t tracker_reference(int index) const;
  void clear_mount(int index);
};

} // namespace flanker::simulation::detail
