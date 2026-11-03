#pragma once
#include <array>
#include <filesystem>
#include <map>
#include <string>
#include "math/fixed.h"
#include "resources/archive.h"
#include "resources/executable.h"
#include "resources/image.h"
#include "resources/shape.h"

namespace flanker {

class game_data {
public:
  explicit game_data(std::filesystem::path const &directory);
  executable image;
  archive shapes_archive;
  std::map<std::string, shape> models;
  std::map<uint16_t, std::string> registry;
  sine_table trigonometry;
  std::array<rgb, 256> palette;
};

} // namespace flanker
