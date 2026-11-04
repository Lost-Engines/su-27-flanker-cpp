#pragma once
#include "math/attitude.h"
#include "simulation/detail/world_state.h"

namespace flanker::simulation::detail {

/// The AI uses its own integer steering model and waypoint phase machines.
class ai_aircraft {
public:
  ai_aircraft(world_state &world, uint32_t actor, angle_table const &angles) : e{world}, a{actor}, angles{angles} {}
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
};

} // namespace flanker::simulation::detail
