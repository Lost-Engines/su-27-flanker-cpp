#pragma once
#include <array>
#include <cstdint>
#include <span>
#include "io/binary.h"

namespace flanker {

struct rgb {
  uint8_t red{0};
  uint8_t green{0};
  uint8_t blue{0};
};

struct indexed_image {
  uint16_t width{0};
  uint16_t height{0};
  int16_t origin_x{0};
  int16_t origin_y{0};
  std::array<rgb, 256> palette;
  bytes pixels;
  bytes coverage;
};

struct palette_marker {
  rgb colour;
  uint8_t index;
};

indexed_image remap_image(std::span<uint8_t const> data, std::array<rgb, 256> const &palette,
  std::span<palette_marker const> markers = {}, int32_t brightness = 16384);
indexed_image decode_image(std::span<uint8_t const> data);

} // namespace flanker
