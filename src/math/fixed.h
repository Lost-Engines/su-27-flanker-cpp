#pragma once
#include <array>
#include <bit>
#include <cstdint>
#include <span>
#include "resources/shape.h"

namespace flanker {

using basis3s = std::array<vector3s, 3>;
using sine_table = std::array<uint16_t, 257>;

int32_t approximate_distance(vector3i const &vector);
int16_t narrow16(int64_t value);
int32_t narrow32(int64_t value);
int32_t shift_left(int32_t value, unsigned count);
int32_t divide(int64_t numerator, int64_t denominator);
uint16_t integer_sqrt(uint32_t value);
int32_t sine(int32_t angle, sine_table const &table);
basis3s identity_basis();
void rotate(basis3s &basis, size_t axis, int32_t angle, sine_table const &table);
void translate(basis3s const &basis, vector3i &position, vector3i const &offset);

class random_sequence {
public:
  explicit random_sequence(uint32_t seed = 1);
  int32_t next(int32_t limit);
  uint32_t state() const;

private:
  uint32_t seed{1};
};

} // namespace flanker
