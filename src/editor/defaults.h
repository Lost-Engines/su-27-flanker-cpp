#pragma once
#include "resources/mission.h"
#include "math/fixed.h"
namespace flanker::editor {
std::array<uint8_t,39> default_header();
mission_record default_weather(sine_table const &table);
}
