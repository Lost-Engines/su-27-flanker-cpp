#include "airports.h"
#include <algorithm>
#include <limits>

namespace flanker::flight {

vector3i airport::runway_start(sine_table const &table) const {
  return {narrow32(int64_t{centre[0]} - (int64_t{half_length} * sine(heading + 4096, table) >> 14)), centre[1], narrow32(int64_t{centre[2]} - (int64_t{half_length} * sine(heading, table) >> 14))};
}

bool airport::outside(vector3i const &position) const {
  vector3i delta;
  for(size_t i{0}; i < 3; ++i) {
    delta[i] = narrow32(int64_t{centre[i]} - position[i]);
  }
  return approximate_distance(delta) >= 48000;
}

airports::airports(data_tables const &image) {
  auto const pointers{image.read(0x463708, 24)};
  for(size_t i{0}; i < entries.size(); ++i) {
    auto &a{entries[i]};
    a.identifier = binary_view{pointers}.read<uint32_t>(i * 4);
    auto const raw{image.read(a.identifier, 34)};
    binary_view const view{raw};
    for(size_t j{0}; j < 3; ++j) {
      a.centre[j] = view.read<int32_t>(10 + j * 4);
    }
    a.half_length = view.read<int32_t>(22);
    a.heading = view.read<int16_t>(30);
  }
}

airport const &airports::nearest(vector3i const &position) const {
  int32_t best{std::numeric_limits<int32_t>::max()};
  airport const *result{&entries.front()};
  for(auto const &a : entries) {
    vector3i delta;
    for(size_t i{0}; i < 3; ++i) {
      delta[i] = narrow32(int64_t{a.centre[i]} - position[i]);
    }
    int32_t const distance{approximate_distance(delta)};
    if(distance < best) {
      if(distance < 48000) {
        return a;
      }
      best = distance;
      result = &a;
    }
  }
  return *result;
}

airport const *airports::find(uint32_t const identifier) const {
  auto const result{std::ranges::find(entries, identifier, &airport::identifier)};
  return result == entries.end() ? nullptr : &*result;
}

airport const *airports::landing_surface(vector3i const &position) const {
  auto const &a{nearest(position)};
  return a.outside(position) ? nullptr : &a;
}

} // namespace flanker::flight
