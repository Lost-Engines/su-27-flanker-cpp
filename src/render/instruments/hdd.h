#pragma once
#include <functional>
#include "render/instruments/hud.h"

namespace flanker::instruments {

std::vector<command> hdd(std::span<uint8_t const> data, state &values, sine_table const &sines, angle_table const &atans, uint32_t font, rectangle clip = {-66, -64, 66, 64}, std::function<std::string(uint32_t)> target_name = {});

} // namespace flanker::instruments
