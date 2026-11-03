#pragma once
#include <array>
#include <span>
#include <vector>
#include "render/types.h"
#include "resources/executable.h"

namespace flanker {

class materials {
public:
  explicit materials(executable const &image);
  uint8_t flat(uint16_t material, int16_t ambient) const;
  uint8_t normal(uint16_t material, view_context const &view, basis3s const &basis, vector3s const &normal) const;
  std::array<uint8_t, 32> mapping;
  uint8_t base{0};

private:
  std::array<uint16_t, 16> levels;
  std::array<uint8_t, 16> families;
};

prepared_model prepare(model_transform const &model, view_context const &view, int16_t coordinate_shift);
void fast_projection(prepared_model &model, view_context const &view);
int16_t outcode(int16_t x, int16_t y, int16_t z);
std::vector<clip_point> project_vertices(prepared_model const &model, std::span<vector3s const> points);
int32_t facing(prepared_model const &model, vector3s const &point, vector3s const &normal);
int32_t model_distance(prepared_model const &model, vector3s const &point, int16_t detail_shift);

} // namespace flanker
