#pragma once
#include "math/attitude.h"

namespace flanker::flight::detail {

/// Shared airport approach geometry used by player and AI navigation.
template<typename memory>
uint32_t prepare_approach(memory &e, uint32_t airport, sine_table const &table) {
  uint32_t const p{airport + 10};
  vector3i centre;
  for(uint32_t i{0}; i < 3; ++i) {
    centre[i] = e.template get<int32_t>(p + i * 4);
  }
  int32_t const heading{e.template get<int16_t>(airport + 0x1e)};
  int32_t const length{e.template get<int32_t>(p + 0xc)};
  int32_t const s{sine(heading, table)};
  int32_t const cosine{sine(heading + 4096, table)};
  e.template put<int16_t>(0x51afec, s);
  e.template put<int16_t>(0x51aff0, cosine);
  e.template put<uint32_t>(airport + 0x22, airport);
  for(auto const &[offset, distance] : std::array<std::pair<uint32_t, int32_t>, 4>{{{0x56, length}, {0x2c, narrow32(int64_t{length} - 9600)}, {0x1c, 640000}, {0x3e, narrow32(-int64_t{length} - 64000)}}}) {
    vector3i const v{narrow32(int64_t{centre[0]} - (int64_t{distance} * cosine >> 14)), centre[1], narrow32(int64_t{centre[2]} - (int64_t{distance} * s >> 14))};
    for(uint32_t i{0}; i < 3; ++i) {
      e.template put<int32_t>(p + offset + i * 4, v[i]);
    }
  }
  auto const slope{normalise14({narrow16(-cosine), 857, narrow16(-s)}).first};
  vector3s const axis{narrow16(cosine), 0, narrow16(s)};
  vector3s const side{narrow16(-s), 0, narrow16(cosine)};
  for(uint32_t i{0}; i < 3; ++i) {
    e.template put<int16_t>(p + 0x38 + i * 2, slope[i]);
    e.template put<int16_t>(p + 0x62 + i * 2, axis[i]);
    e.template put<int16_t>(p + 0x68 + i * 2, side[i]);
  }
  e.template put<int32_t>(p + 0x4a, 1600);
  e.template put<int32_t>(p + 0x4e, 960000);
  e.template put<int32_t>(p + 0x28, 8000000);
  e.template put<int16_t>(p + 0x52, 0x3dd1);
  e.template put<int16_t>(p + 0x54, 136);
  return p;
}

} // namespace flanker::flight::detail
