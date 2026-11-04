#pragma once
#include "render/animation.h"
#include "math/attitude.h"
#include "simulation/detail/world_state.h"

namespace flanker {

uint32_t actor_class(address_space const &state, uint32_t actor);

/// The original render-time pose writers, including actuator and turret caches.
class actor_animation {
public:
  actor_animation(game_data const &data, simulation::detail::world_state &state);
  void write(uint32_t actor, shape_pose &pose);
private:
  game_data const &data;
  simulation::detail::world_state &e;
  model_animation animation;
  angle_table angles;
  void aircraft(uint32_t actor, shape_pose &pose, bool player);
  void surface(uint32_t actor, shape_pose &pose, int kind);
  void mount(uint32_t state, shape_pose &pose);
  void tracker(uint32_t state, shape_pose &pose);
  void slew(uint32_t cache, shape_pose &pose, int16_t yaw, int16_t pitch, bool target);
  std::pair<int16_t, int16_t> direction(uint32_t owner, vector3s const &vector) const;
};

} // namespace flanker
