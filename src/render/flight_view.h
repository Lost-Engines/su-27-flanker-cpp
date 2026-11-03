#pragma once
#include "render/cockpit.h"
#include "render/world.h"

namespace flanker {

class flight_view {
public:
  flight_view(game_data const &data, std::filesystem::path const &directory);
  void look(int x_steps, int y_steps);
  void centre(bool down = false);
  void draw(framebuffer &target, flight::player_telemetry const &player, int32_t tick);
private:
  game_data const &data;
  world_renderer world;
  cockpit_renderer cockpit;
  int head_x{0};
  int head_y{0};
};

} // namespace flanker
