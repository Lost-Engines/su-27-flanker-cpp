#pragma once
#include <map>
#include <optional>
#include <string>
#include "resources/terrain.h"

namespace flanker::flight {

struct terrain_contact {
  int16_t fraction{-1};
  std::optional<vector3i> position;
};

class terrain_queries {
public:
  explicit terrain_queries(std::map<std::string, terrain_tile> const &tiles);
  int32_t height(vector3i const &position) const;
  int32_t height_bound(vector3i const &position, bool individual_cell = false) const;
  int32_t maximum_along_segment(vector3i const &start, vector3i const &end) const;
  /// Original visibility test uses terrain meshes, without the sea-level collision plane.
  bool visible(vector3i const &start, vector3i const &end) const;
  terrain_contact segment(vector3i const &start, vector3i const &end) const;
  static std::pair<int16_t, std::optional<vector3s>> mesh_segment(terrain_node const &mesh, vector3s const &start, vector3s const &end, int16_t best = 32767);
  static std::optional<int16_t> mesh_height(terrain_node const &mesh, int16_t east, int16_t north);

private:
  std::optional<vector3i> tile_segment(int32_t east, int32_t north, vector3i const &start, vector3i const &end) const;
  std::optional<vector3i> trace_meshes(vector3i const &start, vector3i const &end) const;
  std::map<std::string, terrain_tile> const &tiles;
};

} // namespace flanker::flight
