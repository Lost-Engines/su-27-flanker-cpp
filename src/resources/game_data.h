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
#include "resources/terrain.h"

namespace flanker {

class game_data {
public:
  explicit game_data(std::filesystem::path const &directory,bool legacy_terrain = false,bool alternate_terrain = false);
  void select_terrain(std::filesystem::path const &directory,bool legacy,bool alternate = false);
  bool uses_legacy_terrain() const { return legacy_terrain; }
  struct model_metadata {
    vector3s extents{};
    int16_t radius{0};
    int16_t field_02{0};
    int16_t maximum_distance{0};
    uint16_t flags{0};
    std::array<uint8_t, 6> remaining{};
  };
  executable image;
  archive shapes_archive;
  archive maps_archive;
  archive cockpit_archive;
  std::map<std::string, terrain_tile> terrain;
  std::array<model_metadata, 512> metadata;
  std::map<std::string, shape> models;
  std::map<uint16_t, std::string> registry;
  sine_table trigonometry;
  std::array<rgb, 256> palette;
private:
  bool legacy_terrain{false},alternate_terrain{false};
};

} // namespace flanker
