#pragma once
#include <optional>
#include "flight/actuators.h"
#include "render/actors.h"

namespace flanker {

struct shape_pose {
  model_transform transform;
  int16_t count{0};
  std::array<int16_t, 128> parameters{};
};

struct aircraft_appearance {
  uint16_t flags{0};
  uint8_t side{0};
  uint8_t exhaust{0};
  flight::actuators actuators;
  int32_t speed{0};
  int16_t alpha{0};
  int16_t beta{0};
  int16_t mach{0};
  vector3s angular_rates{};
  bool damaged{false};
  bool airborne{false};
  std::vector<int16_t> stores;
};

struct player_appearance {
  bool damaged{false};
  std::array<int16_t, 3> controls{};
  int32_t nozzle{0};
  int32_t rpm{0};
  int16_t indicated_alpha{0};
  model_transform *cache{nullptr};
  bool cache_valid{false};
};

class model_animation {
public:
  explicit model_animation(game_data const &data);
  void common(aircraft_appearance &aircraft, shape_pose &pose) const;
  void ai(aircraft_appearance &aircraft, shape_pose &pose, int32_t tick) const;
  void player(aircraft_appearance &aircraft, shape_pose &pose, player_appearance &input) const;
  flight::actuator_values limits;
private:
  sine_table const &trigonometry;
  std::array<uint16_t, 8> first_colours;
  std::array<uint16_t, 8> second_colours;
};

void effect_pose(shape_pose &pose, int16_t age, std::optional<int16_t> scale);
struct mount_pose {
  uint16_t flags{0};
  int16_t yaw{0};
  int16_t pitch{0};
  int16_t tick{0};
};
void slew_mount(mount_pose &mount, shape_pose &pose, int32_t tick, int16_t yaw, int16_t pitch, bool target);

} // namespace flanker
