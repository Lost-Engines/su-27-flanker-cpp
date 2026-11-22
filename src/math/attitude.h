#pragma once
#include <array>
#include <cstdint>
#include <utility>
#include "math/fixed.h"

namespace flanker {

using basis3i = std::array<vector3i, 3>;
using angle_table = std::array<uint16_t, 257>;

int32_t dot14(vector3s const &a, vector3s const &b);
vector3s cross14(vector3s const &a, vector3s const &b);
std::pair<vector3s, uint32_t> normalise14(vector3s vector);
basis3s orthonormalise14(basis3s const &basis);
basis3s correct_basis14(basis3s const &basis);
int32_t multiply17(int32_t a, int32_t b);
int32_t divide17(int32_t a, int32_t b);
int32_t dot17(vector3i const &a, vector3i const &b);
vector3i cross17(vector3i const &a, vector3i const &b);
basis3i correct_basis17(basis3i const &basis);
vector3i normalise17(vector3i const &vector);
basis3i orthonormalise17(basis3i const &basis);
void rotate17(basis3i &basis, size_t axis, int32_t angle, sine_table const &table);
int32_t angle_atan2(int32_t y, int32_t x, angle_table const &table);

template<typename basis_type>
basis_type transpose(basis_type const &basis) {
  basis_type result;
  for(size_t i{0}; i < 3; ++i) {
    for(size_t j{0}; j < 3; ++j) {
      result[i][j] = basis[j][i];
    }
  }
  return result;
}

} // namespace flanker
