#pragma once
#include <array>
#include <cstdint>
#include "flight/atmosphere.h"
#include "resources/data_tables.h"

namespace flanker::flight {

struct engine_tables {
  explicit engine_tables(data_tables const &image);
  std::array<std::array<int32_t, 7>, 15> aerodynamic_primary;
  std::array<std::array<int32_t, 5>, 9> aerodynamic_secondary;
  std::array<std::array<int32_t, 5>, 8> thrust;
};

struct aerodynamic_result {
  std::array<int32_t, 5> coefficients{};
  std::array<size_t, 2> segments{};
};

aerodynamic_result aerodynamic_coefficients(engine_tables const &tables, int32_t mach, std::array<size_t, 2> segments = {});

struct engines {
  int32_t fuel{9000 * 1024};
  int32_t dry_limit{3000};
  int32_t wet_limit{4500};
  std::array<int32_t, 2> thrust{};
  std::array<int32_t, 2> rpm{};
  std::array<int32_t, 2> temperature{25, 25};
  std::array<int32_t, 2> drag{};
  std::array<bool, 2> running{true, true};
  uint32_t flags{0};
  size_t segment_index{0};

  int32_t limits_and_fuel(engine_tables const &tables, int32_t mach, int32_t altitude_metres, weather_words const &weather);
  bool running_tick(size_t index, int32_t throttle, int32_t home_distance = 0);
};

} // namespace flanker::flight
