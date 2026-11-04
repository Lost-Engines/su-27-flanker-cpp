#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <span>
#include "render/types.h"
#include "resources/image.h"

namespace flanker {

class framebuffer {
public:
  explicit framebuffer(int width = 640, int height = 480);
  void clear(uint8_t colour);
  void draw(std::span<draw_command const> commands);
  void polygon(draw_command const &command);
  void line(point2s a, point2s b, uint8_t colour);
  void bitmap(std::span<uint8_t const> record, point2s point, uint8_t colour);
  void image(indexed_image const &source, std::array<int, 2> position);
  void point(point2s point, uint8_t colour);
  void save_ppm(std::filesystem::path const &path, std::array<rgb, 256> const &palette) const;
  void save_indices(std::filesystem::path const &path) const;
  std::vector<uint32_t> rgba(std::array<rgb, 256> const &palette) const;
  int width{640};
  int height{480};
  point2s origin{320, 240};
  bytes pixels;
};

} // namespace flanker
