#pragma once
#include "render/raster.h"
#include "resources/game_data.h"

namespace flanker {
class mission_clock {
public:
  explicit mission_clock(game_data const &data);
  void draw(framebuffer &target, uint32_t ticks, bool centred) const;
private:
  game_data const &data;
  indexed_image face;
};
}
