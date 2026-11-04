#pragma once
#include "render/instruments/hud.h"

namespace flanker::instruments {
std::vector<command> mini_hud(state &values, sine_table const &sines);
std::vector<command> helmet_cue(state const &values);
} // namespace flanker::instruments
