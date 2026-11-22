#pragma once
#include <algorithm>
#include <bit>
#include <cstdlib>
#include "math/attitude.h"

namespace flanker::simulation::detail {

inline vector3i ai_difference(vector3i const &a, vector3i const &b) {
  return {narrow32(int64_t{a[0]} - b[0]), narrow32(int64_t{a[1]} - b[1]), narrow32(int64_t{a[2]} - b[2])};
}

inline std::pair<vector3s, int> ai_shorten(vector3i const &v, bool scale_up = true) {
  uint64_t maximum{0};
  for(auto x : v) {
    maximum = std::max(maximum, static_cast<uint64_t>(std::abs(int64_t{x})));
  }
  int shift{maximum ? static_cast<int>(std::bit_width(maximum)) - 14 : 0};
  if(!scale_up) {
    shift = std::max(0, shift);
  }
  vector3s out;
  for(size_t i{0}; i < 3; ++i) {
    out[i] = narrow16(shift >= 0 ? v[i] >> shift : shift_left(v[i], static_cast<unsigned>(-shift)));
  }
  return {out, shift};
}

inline vector3s ai_direction(vector3i const &v) {
  return normalise14(ai_shorten(v).first).first;
}

inline std::pair<vector3s, int32_t> ai_unit(vector3i const &v) {
  auto const [shortened, shift]{ai_shorten(v, false)};
  auto const [unit, length]{normalise14(shortened)};
  return {unit, shift_left(narrow16(length), static_cast<unsigned>(shift))};
}

} // namespace flanker::simulation::detail
