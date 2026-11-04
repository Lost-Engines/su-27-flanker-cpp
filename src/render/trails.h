#pragma once
#include "render/geometry.h"

namespace flanker {

struct smoke_trail {
  vector3i position{};
  uint8_t flags{0};
  uint8_t width_shift{0};
  uint8_t material{0};
  int32_t active{0};
  int32_t age{0};
  int32_t age_offset{0};
  int16_t first{0};
  int16_t last{0};
  std::array<vector3s, 40> history{};
};

struct trail_polygon {
  std::vector<point2s> points;
  uint8_t colour{0};
  int16_t pattern{0};
  int16_t depth{0};
};

struct trail_drawing {
  std::vector<vector3s> vertices;
  std::vector<trail_polygon> polygons;
};

trail_drawing render_trail(smoke_trail &trail, view_context const &view,
  model_transform const &camera, materials const &colours, std::array<uint16_t, 4> const &indices);

} // namespace flanker
