#pragma once
#include <cstdint>
#include <span>
#include <string_view>
#include "render/raster.h"

namespace flanker {

class bitmap_font {
public:
  explicit bitmap_font(std::span<uint8_t const> data);
  void draw(framebuffer &target, int x, int y, std::string_view text, uint8_t colour) const;
  int width{8};
  int height{8};

private:
  bytes glyphs;
};

} // namespace flanker
