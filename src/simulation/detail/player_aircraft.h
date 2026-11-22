#pragma once
#include "flight/actuators.h"
#include "flight/detail/environment.h"
#include "simulation/detail/aircraft.h"

namespace flanker::simulation::detail {

enum class player_request : uint32_t {
  engine_failure,
  radar,
  eos,
  depart_flight,
  system_key,
  group_departure,
  reassign,
  nav_next,
  sensor_reset,
  sensor_mode,
  sensor_next,
  detach_chute,
  navigation,
  sensors,
  autopilot,
  ground_warning,
  send_event,
  terrain,
  contact,
  sound,
  cobra,
  eject,
  sensor_recentre,
  sensor_track_mode,
  countermeasures,
  all_order,
  one_order,
  assigned,
  tail,
  wingman_message,
  wingman_payload,
  camera_key,
  crash_feedback,
  flight_completed,
  crash_effect,
  detach_engine_effect
};

/// The original single local player, backed by the mission's shared state.
class player_aircraft {
public:
  player_aircraft(world_state &world, game_data const &data, weapon_catalogue const &weapons);
  std::function<void(uint32_t)> release_engine_trail;
  std::function<void()> reset_input;
  std::function<void()> reset_sensors;
  void initialise(vector3i const &position, int16_t heading, uint32_t definition,
    uint32_t descriptor, uint32_t route, int16_t waypoint, uint32_t leader);
  std::function<int32_t(player_request, std::span<int32_t const>)> request;
  std::function<int16_t(int16_t)> random;
  int32_t main_tick();
  void movement_step(bool fine = true);
  void automatic_control();
  void navigation_tick();
  void next_navigation();
  bool ground_warning() const;
  void cobra();
  void depart_flight();
  void update_actuators();
  void warning(int32_t kind, int32_t duration);
  void radio_message(int32_t member, uint8_t message);
  void radio_tick();
  void fail_systems(uint32_t mask);
  void handle_event(actor_event const &event);
  int32_t systems_tick();
  void system_key(uint32_t key);
  void radio_member(int32_t member);
  flight::detail::environment environment;
  static uint32_t constexpr address{0x481d50};
private:
  int32_t call(player_request kind, std::initializer_list<int32_t> arguments = {}) {
    return request(kind, {arguments.begin(), arguments.size()});
  }
  void actuate(flight::actuator_change operation, uint16_t mask);
  world_state &e;
  game_data const &data;
  weapon_catalogue const &weapons;
};

} // namespace flanker::simulation::detail
