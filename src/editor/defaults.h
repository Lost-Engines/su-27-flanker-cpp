#pragma once
#include "math/fixed.h"
#include "resources/mission.h"
namespace flanker::editor {
std::array<uint8_t, 39> default_header();
mission_record default_weather(sine_table const &table);
}
