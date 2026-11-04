#pragma once
#include <functional>
#include "flight/airports.h"
#include "math/attitude.h"
#include "resources/mission.h"
#include "simulation/detail/aircraft.h"

namespace flanker::simulation::detail {

bool launch_runway(world_state &world, flight::airports const &airports, sine_table const &table,
  vector3i &position, int16_t &heading, int32_t members, vector3s &spacing);

/// Timed flight creation, including runway queues and interception launches.
class mission_spawner {
public:
  mission_spawner(world_state &world, game_data const &data, weapon_catalogue const &weapons);
  std::function<uint32_t(size_t)> allocate_actor;
  std::function<bool(vector3i &, int16_t &, int32_t, vector3s &)> runway;
  std::function<void(vector3i const &, int16_t, uint32_t, uint32_t, uint32_t, int16_t, uint32_t)> player;
  std::function<void()> player_view;
  std::function<void()> player_sound;
  std::function<void(int32_t)> player_wingman;
  std::function<void(uint32_t)> release_data;
  std::function<uint8_t()> network_slot;
  std::function<int16_t(int16_t)> random;
  std::function<void(uint8_t)> register_side;
  std::function<void(uint32_t, uint32_t)> schedule;
  std::function<void(uint32_t)> initial_spawn;
  void prepare(uint32_t task, aircraft_definition const &flight);
  int32_t spawn(uint32_t task);
  void recover(uint32_t actor);
private:
  world_state &e;
  game_data const &data;
  weapon_catalogue const &weapons;
  angle_table angles;
  void note_player_member(uint32_t actor);
};

} // namespace flanker::simulation::detail
