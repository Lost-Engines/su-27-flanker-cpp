#pragma once
#include "render/instruments/hud.h"

namespace flanker::instruments {

struct needle_geometry {
  point centre{};
  int32_t outer{0};
  int32_t inner{0};
  int32_t width{1};
  uint8_t colour_slot{0};
};

struct dial_definition {
  needle_geometry needle;
  uint32_t source{0};
  uint32_t curve{0};
  int32_t count{0};
  int32_t period{0};
  int32_t shift{0};
};

std::vector<command> needle(needle_geometry const &geometry, int32_t angle, state const &values, sine_table const &sines);
std::vector<command> dial(dial_definition const &definition, state const &values, sine_table const &sines);
std::vector<command> compass(std::span<uint8_t const> data, state const &values, sine_table const &sines, angle_table const &atans);
std::vector<command> attitude(state &values, sine_table const &sines, bool image_visible = true, bool smooth_slip = true);
std::vector<command> turn_slip(state &values, sine_table const &sines);
std::vector<command> indicators(uint32_t source, uint16_t mask, uint32_t table, state const &values);

} // namespace flanker::instruments
