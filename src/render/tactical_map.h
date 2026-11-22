#pragma once
#include "math/attitude.h"
#include "render/mission_clock.h"
#include "render/world.h"
#include "resources/font.h"
#include "simulation/mission_runtime.h"

namespace flanker {

class tactical_map_renderer {
public:
  explicit tactical_map_renderer(game_data const &data);
  void draw(framebuffer &target, simulation::mission_runtime &mission);
private:
  game_data const &data;
  world_renderer terrain;
  framebuffer background;
  mission_clock clock;
  bitmap_font font;
  angle_table atans;
  bool cached{false};
  vector3i previous{};
  void label(framebuffer &target, address_space const &state, uint32_t actor);
};
} // namespace flanker
