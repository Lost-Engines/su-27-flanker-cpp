#include "engines.h"
#include <algorithm>
#include <cstdlib>
#include <stdexcept>

namespace flanker::flight {
namespace {

template<typename table_type>
size_t segment(table_type const &table, int32_t const value, size_t index) {
  while(value < table.at(index)[0]) {
    if(index == 0) {
      throw format_error{"value below original coefficient table"};
    }
    --index;
  }
  while(table.at(index + 1)[0] < value) {
    ++index;
  }
  return index;
}

template<typename table_type>
void read_table(table_type &table, data_tables const &image, uint32_t const address) {
  auto const raw{image.read(address, table.size() * table[0].size() * 4)};
  binary_reader reader{binary_view{raw}};
  for(auto &row : table) {
    for(auto &value : row) {
      value = reader.read<int32_t>();
    }
  }
}

} // anonymous namespace

engine_tables::engine_tables(data_tables const &image) {
  read_table(aerodynamic_primary, image, 0x4639c8);
  read_table(aerodynamic_secondary, image, 0x463b98);
  read_table(thrust, image, 0x463928);
}

aerodynamic_result aerodynamic_coefficients(engine_tables const &tables, int32_t const mach, std::array<size_t, 2> segments) {
  segments[0] = segment(tables.aerodynamic_primary, mach, segments[0]);
  segments[1] = segment(tables.aerodynamic_secondary, mach, segments[1]);
  auto const &p{tables.aerodynamic_primary[segments[0]]};
  auto const &q{tables.aerodynamic_secondary[segments[1]]};
  int32_t const delta{mach - p[0]};
  /// Both interpolations use the primary grid's origin, including the original mismatch.
  auto const interpolate {
    [delta](int32_t const base, int32_t const slope) {
      return narrow32(int64_t{base} + (narrow32(int64_t{slope} * delta) >> 12));
    }
  }
  ;
  return {{interpolate(p[1], p[2]), interpolate(p[5], p[6]), interpolate(p[3], p[4]), interpolate(q[1], q[2]), interpolate(q[3], q[4])}, segments};
}

int32_t engines::limits_and_fuel(engine_tables const &tables, int32_t const mach, int32_t const altitude_metres, weather_words const &weather) {
  if(fuel < 1) {
    dry_limit = 0;
    wet_limit = 0;
    return 0;
  }
  segment_index = segment(tables.thrust, mach, segment_index);
  auto const &row{tables.thrust[segment_index]};
  int32_t const delta{mach - row[0]};
  int32_t dry{narrow32(int64_t{row[1]} + (narrow32(int64_t{delta} * row[2]) >> 12))};
  int32_t const wet{narrow32(int64_t{row[3]} + (narrow32(int64_t{delta} * row[4]) >> 12))};
  int32_t const altitude{std::min(4096, divide(shift_left(altitude_metres, 12), 20000))};
  int32_t const factor{4096 - (narrow32(int64_t{altitude} * altitude) >> 12)};
  dry = narrow32(int64_t{factor} * dry) >> 12;
  dry_limit = narrow32(int64_t{weather[3]} * dry) >> 14;
  wet_limit = narrow32((narrow32(int64_t{factor} * wet) >> 12) - dry + dry_limit);
  int64_t losses{0};
  for(size_t i{0}; i < thrust.size(); ++i) {
    int32_t const rate{rpm[i] <= 4096 ? narrow32(773 * weather[2]) >> 14 : 2184};
    losses += narrow32(int64_t{thrust[i]} * rate) >> 10;
  }
  int32_t const loss{narrow32(losses) >> 1};
  fuel = narrow32(int64_t{fuel} - loss);
  return loss;
}

bool engines::running_tick(size_t const index, int32_t const throttle, int32_t const home_distance) {
  int32_t target_rpm{0};
  int32_t target_thrust{0};
  if(throttle < 819) {
    target_rpm = 2700;
  } else if(throttle < 3560) {
    target_rpm = 2700 + divide(throttle * 1396, 3560);
    target_thrust = divide(int64_t{dry_limit} * throttle, 3560);
  } else if(throttle < 3750) {
    target_rpm = 4096;
    target_thrust = dry_limit;
  } else {
    target_rpm = divide(shift_left(throttle, 12), 3560);
    target_thrust = divide(int64_t{wet_limit} * throttle, 4096);
  }
  int const shift{rpm.at(index) <= 4096 ? 5 : 4};
  auto const approach{[shift](int32_t const value, int32_t const target){
    int32_t const difference{narrow32(int64_t{target} - value)};
    return std::abs(int64_t{difference}) < 64 ? target : narrow32(int64_t{value} + (difference >> shift));
  }};
  thrust[index] = approach(thrust[index], target_thrust);
  rpm[index] = approach(rpm[index], target_rpm);
  uint32_t const bit{0x200U << index};
  flags = rpm[index] > 4096 ? flags | bit : flags & ~bit;
  temperature[index] = ((std::min(4096, rpm[index]) - 2700) >> 2) + 320;
  bool warning{false};
  if(fuel <= 0) {
    running[index] = false;
    fuel = 0;
    thrust[index] = 0;
    flags = (flags & ~0x600U) | 0x40;
  } else if((fuel >> 11) - (home_distance >> 15) - 400 < 0) {
    warning = !(flags & 0x40);
    flags |= 0x40;
  } else {
    flags &= ~0x40U;
  }
  drag[index] = thrust[index] == 0 ? 61 : 0;
  return warning;
}

} // namespace flanker::flight
