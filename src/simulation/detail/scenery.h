#pragma once
#include <functional>
#include <map>
#include "flight/terrain_queries.h"
#include "simulation/detail/aircraft.h"

namespace flanker::simulation::detail {

using scenery_cell = std::array<uint16_t, 2>;

/// Mutable cell slots and the original spatial iterator. Addresses are data keys.
class scenery_store {
public:
  scenery_store(world_state &world, game_data const &data, flight::terrain_queries const &terrain);
  std::map<scenery_cell, uint32_t> cells;
  std::function<uint32_t(scenery_cell, int)> lookup;
  std::function<uint32_t(size_t)> allocate_actor;
  std::function<uint32_t(uint32_t, size_t)> grow;
  std::function<int32_t(vector3i const &)> height;

  uint32_t load_cell(scenery_cell key, int mode);
  uint32_t add(uint32_t table, int16_t model, vector3s const &position, int16_t heading);
  void remove_slot(uint32_t table, int16_t index);
  void detach(uint32_t actor);
  void remove(uint32_t actor);
  void update(uint32_t actor);
  void crater(int16_t model, vector3i const &position, int16_t heading);
  void construct(uint32_t actor, uint16_t model, std::span<uint8_t const> descriptor);

  void begin(uint32_t iterator, vector3i const &position, int32_t radius, int16_t mask);
  using predicate = std::function<bool(uint32_t, vector3i const &)>;
  uint32_t next(uint32_t iterator, predicate const &accept = {});
  void select_target(uint32_t output, vector3i const &position, int32_t radius, uint16_t include, uint16_t exclude);
  bool contact_candidate(uint32_t actor, uint32_t slot, vector3i const &position,
    int32_t distance, int32_t own_radius, bool skip_decorative, vector3s const &direction, int32_t &interval) const;
  int32_t contact(uint32_t actor, int32_t radius, bool skip_decorative);
private:
  world_state &e;
  game_data const &data;
  void live_count(int delta);
  void replace_table(uint32_t old_address, uint32_t new_address);
};

} // namespace flanker::simulation::detail
