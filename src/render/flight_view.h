#pragma once
#include "render/cockpit.h"
#include "render/lighting.h"
#include "render/world.h"

namespace flanker {

class flight_view {
public:
  flight_view(game_data const &data, std::filesystem::path const &directory);
  void look(int x_steps, int y_steps);
  void centre(bool down = false);
  std::array<rgb, 256> const &palette() const;
  void draw(framebuffer &target, flight::player_telemetry const &player, int32_t tick);
private:
  game_data const &data;
  world_renderer world;
  cockpit_renderer cockpit;
  time_lighting time_of_day;
  lighting_state lighting;
  palette_effects effects;
  std::array<rgb, 256> colours;
  bool light_initialised{false};
  int head_x{0};
  int head_y{0};
};

} // namespace flanker
