#pragma once
#include <optional>
#include "render/types.h"

namespace flanker {
struct opengl_polygon {
  std::vector<std::array<int32_t,2>> points;
  std::vector<uint8_t> colours;
  bool smooth{false}, blend{false}, stipple{false};
  uint8_t alpha{255};
  std::array<uint8_t,128> mask{};
};
// Screen-space submission at 0x43df07 / 0x43e63b, independent of a GL context.
std::optional<opengl_polygon> prepare_opengl_polygon(draw_command const &command,int width,int height,point2s origin);
} // namespace flanker
