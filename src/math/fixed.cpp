#include "fixed.h"
#include <algorithm>
#include <cstdlib>
#include <limits>
#include <stdexcept>

namespace flanker {

int32_t approximate_distance(vector3i const &vector) {
  std::array<int64_t, 3> values;
  for(size_t i{0}; i < 3; ++i) {
    values[i] = std::abs(int64_t{vector[i]});
  }
  std::sort(values.begin(), values.end());
  return narrow32(values[2] + values[1] / 3 + (values[0] >> 2));
}

int16_t narrow16(int64_t const value) {
  return std::bit_cast<int16_t>(static_cast<uint16_t>(value));
}

int32_t narrow32(int64_t const value) {
  return std::bit_cast<int32_t>(static_cast<uint32_t>(value));
}

int32_t shift_left(int32_t const value, unsigned const count) {
  return std::bit_cast<int32_t>(static_cast<uint32_t>(value) << (count & 31));
}

int32_t divide(int64_t const numerator, int64_t const denominator) {
  if(denominator == 0 || (numerator == std::numeric_limits<int64_t>::min() && denominator == -1)) {
    throw std::runtime_error{"undefined original integer division"};
  }
  return narrow32(numerator / denominator);
}

uint16_t integer_sqrt(uint32_t const value) {
  /// Preserve the original Newton iteration's termination and 16-bit result.
  if(value == 0) {
    return 0;
  }
  uint32_t root{1U << ((std::bit_width(value) - 1) / 2)};
  for(size_t i{0}; i < 64; ++i) {
    uint32_t const quotient{value / root};
    root = (root + quotient) >> 1;
    uint32_t const delta{quotient - root};
    if(delta == 0 || (delta & 65535) == 1) {
      return static_cast<uint16_t>(root);
    }
  }
  throw std::runtime_error{"original square root did not converge"};
}

int32_t sine(int32_t const angle, sine_table const &table) {
  int32_t const original{narrow16(angle)};
  int32_t const folded{(original & 0x1000) ? -original + 0x2000 : original};
  size_t const index{static_cast<size_t>((folded & 0x1ff0) >> 4)};
  int32_t const value{table[index] + ((int32_t{table[std::min(index + 1, table.size() - 1)]} - table[index]) * (folded & 15) >> 4)};
  return (original & 0x2000) ? -value : value;
}

basis3s identity_basis() {
  return {{{16384, 0, 0}, {0, 16384, 0}, {0, 0, 16384}}};
}

void rotate(basis3s &basis, size_t const axis, int32_t const angle, sine_table const &table) {
  /// The original rounds each product before adding the rotation terms.
  int32_t const s{sine(angle, table)};
  int32_t const c{sine(angle + 0x1000, table)};
  size_t const a{(axis + 1) % 3};
  size_t const b{(axis + 2) % 3};
  auto const left{basis[a]};
  auto const right{basis[b]};
  for(size_t i{0}; i < 3; ++i) {
    basis[a][i] = narrow16((left[i] * c >> 14) + (right[i] * s >> 14));
    basis[b][i] = narrow16((right[i] * c >> 14) - (left[i] * s >> 14));
  }
}

void translate(basis3s const &basis, vector3i &position, vector3i const &offset) {
  /// Translation sums the full products before rounding, unlike rotation.
  for(size_t i{0}; i < 3; ++i) {
    int64_t sum{0};
    for(size_t j{0}; j < 3; ++j) {
      sum += int64_t{basis[j][i]} * offset[j];
    }
    position[i] = narrow32(position[i] + (sum >> 14));
  }
}

random_sequence::random_sequence(uint32_t const seed) : seed{seed} {
}

int32_t random_sequence::next(int32_t const limit) {
  seed = seed * 0x015a4e35U + 1;
  return narrow32(int64_t{(seed >> 16) & 0x7fff} * limit) >> 15;
}

uint32_t random_sequence::state() const {
  return seed;
}

} // namespace flanker
