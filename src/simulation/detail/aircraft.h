#pragma once
#include "resources/game_data.h"
#include "simulation/detail/world_state.h"
#include "simulation/payloads.h"

namespace flanker::simulation::detail {

void construct_actor(world_state &world, uint32_t actor, uint32_t model, bool moving);
void construct_aircraft(world_state &world, uint32_t actor, uint32_t definition);
void enter_aircraft_waypoint(world_state &world, uint32_t actor, int32_t command, weapon_catalogue const &weapons);
void construct_ai_aircraft(world_state &world, uint32_t actor, vector3i const &position,
  int16_t heading, uint32_t definition, std::span<uint8_t const> descriptor,
  uint32_t route, int16_t initial_waypoint, uint32_t leader,
  game_data const &data, weapon_catalogue const &weapons);
void initialise_aircraft(world_state &world, uint32_t actor, vector3i const &position,
  int16_t heading, uint32_t definition, std::span<uint8_t const> descriptor,
  uint32_t route, int16_t initial_waypoint, uint32_t leader,
  game_data const &data, weapon_catalogue const &weapons);
void move_actor(world_state &world, uint32_t actor, bool fine = true);
void move_aircraft(world_state &world, uint32_t actor, bool fine = true);
void display_actor(world_state &world, uint32_t actor, int16_t milliseconds, bool enabled = true);
void display_player(world_state &world, uint32_t actor, int16_t milliseconds, bool enabled = true);
void display_aircraft(world_state &world, uint32_t actor, int16_t milliseconds, bool enabled = true);

} // namespace flanker::simulation::detail
