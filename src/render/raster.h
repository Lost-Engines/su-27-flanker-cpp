#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <span>
#include "render/types.h"
#include "resources/image.h"

namespace flanker {

class framebuffer;
class scene_backend {
public:
  virtual ~scene_backend() = default;
  virtual void draw(framebuffer &target, std::span<draw_command const> commands) = 0;
};

class framebuffer {
public:
  explicit framebuffer(int width = 640, int height = 480);
  void clear(uint8_t colour);
  void tint_colours(int32_t strength, std::array<int32_t, 3> const &colour);
  void write(size_t at, uint8_t colour) {
    pixels[at] = colour;
    if(!colour_coverage.empty()) {
      colour_coverage[at] = 0;
    }
  }
  void fill(size_t at, size_t count, uint8_t colour);
  void copy_span(size_t at, framebuffer const &source, size_t from, size_t count);
  void inherit_backend(framebuffer const &source) {
    backend = source.backend;
    scene_palette = source.scene_palette;
  }
  scene_backend *backend{nullptr};
  std::array<rgb, 256> scene_palette{};
  std::vector<uint32_t> colour_pixels;
  bytes colour_coverage;
  uint8_t ground_detail_colour(point2s position) const;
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
