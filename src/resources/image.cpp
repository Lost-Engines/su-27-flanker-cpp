#include "image.h"
#include <algorithm>
#include <cstdlib>

namespace flanker {

indexed_image decode_image(std::span<uint8_t const> const data) {
  /// Preserve transparency independently of palette index zero.
  binary_view const file{data, "IMG"};
  auto const magic{file.read<uint16_t>(0)};
  indexed_image image;
  image.width = file.read<uint16_t>(2);
  image.height = file.read<uint16_t>(4);
  image.origin_x = file.read<int16_t>(6);
  image.origin_y = file.read<int16_t>(8);
  auto const colours{file.read<uint16_t>(10)};
  file.require(magic == 0x149 || magic == 0x249, "unsupported image format");
  file.require(image.width > 0 && image.width <= 8192 && image.height > 0 && image.height <= 8192 && colours > 0 && colours <= 256, "invalid dimensions or palette");
  std::array<bool, 256> defined{};
  for(size_t i{0}; i < colours; ++i) {
    auto const entry{file.range(12 + i * 4, 4)};
    file.require(!defined[entry[0]], "duplicate palette index");
    defined[entry[0]] = true;
    image.palette[entry[0]] = {entry[1], entry[2], entry[3]};
  }
  image.pixels.resize(size_t{image.width} * image.height);
  image.coverage.resize(image.pixels.size());
  auto const span{[&](size_t const row, size_t const column, std::span<uint8_t const> const pixels){
    file.require(column <= image.width && pixels.size() <= image.width - column, "span outside image");
    for(auto const value : pixels) {
      file.require(defined[value], "undefined palette index");
    }
    size_t const offset{row * image.width + column};
    std::copy(pixels.begin(), pixels.end(), image.pixels.data() + offset);
    std::fill_n(image.coverage.data() + offset, pixels.size(), 255);
  }};
  size_t const end{12 + size_t{colours} * 4};
  if(magic == 0x149) {
    file.require(file.size() == end + image.pixels.size(), "incorrect raw image length");
    for(size_t row{0}; row < image.height; ++row) {
      span(row, 0, file.range(end + row * image.width, image.width));
    }
  } else {
    size_t const table_end{end + (size_t{image.height} + 1) * 4};
    file.require(file.read<uint32_t>(end) == table_end && file.read<uint32_t>(end + size_t{image.height} * 4) == file.size(), "incorrect row table bounds");
    for(size_t row{0}; row < image.height; ++row) {
      size_t const start{file.read<uint32_t>(end + row * 4)};
      size_t const stop{file.read<uint32_t>(end + (row + 1) * 4)};
      file.require(start <= stop, "descending row offsets");
      binary_reader reader{binary_view{file.range(start, stop - start), "IMG row"}};
      auto const count{reader.read<uint16_t>()};
      size_t column{0};
      for(size_t i{0}; i < count; ++i) {
        column += reader.read<uint16_t>();
        auto const length{reader.read<uint16_t>()};
        span(row, column, reader.take(length));
        column += length;
      }
      reader.done();
    }
  }
  return image;
}

indexed_image remap_image(std::span<uint8_t const> const raw, std::array<rgb, 256> const &palette,
  std::span<palette_marker const> const markers, int32_t const brightness) {
  auto result{decode_image(raw)};
  std::array<uint8_t, 256> mapping{};
  for(size_t i{0}; i < mapping.size(); ++i) {
    auto const original{result.palette[i]};
    rgb const c{static_cast<uint8_t>(original.red * brightness >> 14), static_cast<uint8_t>(original.green * brightness >> 14), static_cast<uint8_t>(original.blue * brightness >> 14)};
    int best{1000};
    for(size_t j{0}; j < 160; ++j) {
      auto const d{palette[j]};
      int const distance{std::abs((c.red & 252) - (d.red & 252)) + std::abs((c.green & 252) - (d.green & 252)) + std::abs((c.blue & 252) - (d.blue & 252))};
      if(distance < best) {
        best = distance;
        mapping[i] = static_cast<uint8_t>(j);
      }
    }
    for(auto const &marker : markers) {
      if(original.red == marker.colour.red && original.green == marker.colour.green && original.blue == marker.colour.blue) {
        mapping[i] = marker.index;
        break;
      }
    }
  }
  for(auto &pixel : result.pixels) {
    pixel = mapping[pixel];
  }
  return result;
}

} // namespace flanker
