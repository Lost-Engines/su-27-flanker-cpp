#pragma once
#include <memory>
#include <string>
#include "flight/input.h"
#include "resources/game_data.h"
#include "resources/mission.h"

namespace flanker::flight {

struct navigation_telemetry {
  int32_t mode{0};
  int8_t landing_phase{1};
  uint32_t display_flags{0};
  uint16_t course{0};
  int16_t steering_yaw{0};
  int16_t steering_pitch{0};
  int16_t requested_speed{0};
  int16_t requested_height{0};
  uint16_t bearing{0};
  int32_t desired_altitude{0};
  int32_t range{0};
  int16_t heading_error{0};
  int16_t localiser{0};
  int16_t glideslope{0};
  int16_t target_bank{0};
  int32_t hold_altitude{0};
  int16_t waypoint_index{0};
  std::span<waypoint const> route;
  vector3i airport_centre{};
  vector3i approach_point{};
};

struct player_visuals {
  uint32_t actor_flags{0};
  uint16_t model_flags{0};
  uint16_t actuator_demand{0};
  uint8_t side{0};
  uint8_t exhaust{0};
  std::array<int16_t, 3> controls{};
  int32_t nozzle{0};
  bool damaged{false};
  std::vector<int16_t> stores;
};

struct player_telemetry {
  vector3i position{};
  basis3s basis{identity_basis()};
  int32_t speed{0};
  int32_t altitude_metres{0};
  int32_t altitude_above_ground{0};
  int32_t heading{0};
  int32_t bank{0};
  int32_t pitch{0};
  int32_t fuel{0};
  int16_t mach{0};
  int16_t g_load{128};
  std::array<int32_t, 2> rpm{};
  std::array<int16_t, 7> actuators{};
  int32_t regime{0};
  uint16_t model{68};
  uint32_t system_flags{0};
  bool impacted{false};
  int16_t indicated_speed{0};
  int16_t angle_of_attack{0};
  int16_t sideslip{0};
  vector3s velocity{};
  vector3s angular_rates{};
  vector3s body_acceleration{};
  basis3s flight_path_basis{};
  std::array<int32_t, 2> engine_temperature{};
  int32_t air_density{0};
  int32_t filtered_altitude{0};
  uint16_t actuator_lights{0};
  int32_t slip_angle{0};
  int16_t lateral_load{0};
  vector3s relative_up{};
  basis3s roll_basis{};
  navigation_telemetry navigation;
  int32_t mission_time{0};
  int32_t cloud_type{0};
  int32_t cloud_base{0};
  uint32_t weather_seed{0};
  player_visuals visuals;

};

enum class player_action {
  gear,
  flaps,
  airbrake,
  cobra,
  autopilot,
  altitude_hold,
  navigation,
  navigation_mode,
  next_waypoint
};

namespace detail {
struct player_probe;
}

class player {
public:
  player(game_data const &data, mission const &mission);
  ~player();
  player(player const&) = delete;
  player &operator=(player const&) = delete;
  controls input;
  void main_tick();
  void movement_step();
  void action(player_action action);
  void wheel_brakes(bool held);
  player_telemetry telemetry() const;
  int32_t ticks() const;

private:
  friend struct detail::player_probe;
  struct implementation;
  std::unique_ptr<implementation> state;
};

} // namespace flanker::flight
