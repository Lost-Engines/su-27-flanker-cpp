#pragma once
#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <vector>
#include "io/binary.h"

namespace flanker {

using vector3s = std::array<int16_t, 3>;
using vector3i = std::array<int32_t, 3>;

struct shape_curve {
  uint16_t parameter{0};
  std::vector<std::array<int16_t, 2>> points;
};

struct shape_command {
  uint16_t word{0};
  uint16_t argument{0};
  std::optional<shape_curve> curve;
};

struct shape_surface {
  uint8_t kind{0};
  std::vector<uint16_t> indices;
  uint16_t colour{0};
  uint16_t back_colour{0};
  uint16_t pattern_colour{0};
  uint16_t edge_colour{0};
  uint16_t pattern{0};
  uint16_t reserved{0};
  vector3s normal{};
  bool vertex_normals{false};
  uint16_t reference{0};
  uint16_t condition{0};
  vector3s translation{};
  std::vector<shape_command> commands;
};

struct shape_lod {
  uint16_t threshold{0};
  uint8_t flags{0};
  uint16_t surfaces{0};
  uint16_t vertices{0};
};

struct shape_order {
  vector3s normal{};
  std::vector<uint16_t> surfaces;
};

struct shape_shadow {
  uint16_t threshold{0};
  uint16_t vertices{0};
  std::vector<uint16_t> surfaces;
};

struct shape_node {
  std::string name;
  uint16_t radius{0};
  uint16_t field_05{0};
  uint16_t flags{0};
  int16_t coordinate_shift{0};
  float scale{0};
  std::vector<shape_lod> lod;
  std::vector<vector3s> vertices;
  std::vector<shape_surface> surfaces;
  std::vector<shape_order> ordering;
  std::vector<int16_t> parameters;
  std::optional<shape_shadow> shadow;
};

class shape {
public:
  explicit shape(std::span<uint8_t const> data, std::string const &name = "SSH");
  std::map<size_t, shape_node> nodes;
  std::vector<std::string> warnings;

private:
  void read_node(binary_view const &file, size_t offset, size_t depth);
};

} // namespace flanker
