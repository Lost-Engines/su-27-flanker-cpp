#pragma once
#include "flight/terrain_queries.h"
#include "math/attitude.h"
#include "simulation/detail/world_state.h"

namespace flanker::simulation::detail {

/// The AI uses its own integer steering model and waypoint phase machines.
class ai_aircraft {
public:
  ai_aircraft(world_state &world, uint32_t actor, angle_table const &angles) : e{world}, a{actor}, angles{angles} {}
  enum class preparation { behaviour, formation, delayed };
  std::function<void(int32_t)> message = [](int32_t) { throw format_error{"AI message delivery is not connected"}; };
  std::function<void(int32_t)> enter_waypoint = [](int32_t) { throw format_error{"AI waypoint entry is not connected"}; };
  std::function<uint32_t()> approach_for = []() -> uint32_t { throw format_error{"AI approach lookup is not connected"}; };
  std::function<void(int32_t, int32_t)> group_event = [](int32_t, int32_t) { throw format_error{"AI group event is not connected"}; };
  std::function<void()> group_complete = [] { throw format_error{"AI group completion is not connected"}; };
  std::function<void()> drop_brake_parachute = [] { throw format_error{"AI brake parachute is not connected"}; };
  std::function<void(int32_t)> player_wingman = [](int32_t) { throw format_error{"AI wingman notification is not connected"}; };
  int32_t takeoff();
  int32_t special_manoeuvre();
  int32_t release_formation(vector3i const &waypoint, int32_t command);
  int32_t land(flight::terrain_queries const &terrain);
  void landing_alignment();
  preparation prepare(flight::terrain_queries const &terrain);
  std::pair<int32_t, int32_t> terrain_following(flight::terrain_queries const &terrain, int32_t climb_limit, int32_t held_altitude, int32_t minimum) const;
  int32_t bank_to_up();
  int32_t level_attitude();
  int32_t altitude(int32_t target, int32_t limit = 0);
  int32_t toward_waypoint(vector3i const &waypoint);
  int32_t pass_waypoint(vector3i const &waypoint);
  int32_t follow_route(vector3i const &waypoint, int32_t command);
  void correct_basis();
  void set_level_up();
  void set_forward(vector3s const &forward);

private:
  world_state &e;
  uint32_t a;
  angle_table const &angles;
  template<typename type = int32_t> type get(uint32_t offset) const { return e.get<type>(a + offset); }
  template<typename type = int32_t> void put(uint32_t offset, int64_t value) { e.put<type>(a + offset, value); }
  vector3s vector(uint32_t offset) const { return e.vector(a + offset); }
  void set_vector(uint32_t offset, vector3s const &v) { e.set_vector(a + offset, v); }
  std::pair<int16_t, vector3s> direction_change() const;
  void actuate(bool set, uint16_t mask);
  void note_player_member(uint32_t actor);
};

bool reserve_runway(world_state &world, uint32_t approach, int32_t duration);

} // namespace flanker::simulation::detail
