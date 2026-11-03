#pragma once
#include <array>
#include <cstdint>
#include <utility>
#include "math/fixed.h"

namespace flanker::flight {

using weather_words = std::array<int16_t, 20>;
weather_words derive_weather(weather_words words, sine_table const &table);
std::pair<int16_t, int32_t> air_data(weather_words const &weather, int32_t altitude_metres, int32_t speed_half_ms);
std::pair<int16_t, vector3s> wind_at(weather_words const &weather, int32_t altitude);

} // namespace flanker::flight
