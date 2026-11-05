#pragma once
#include <array>
#include "resources/game_data.h"

namespace flanker::detail {

inline std::array<rgb, 256> const &map_palette(game_data const &data) {
  return data.map_colours;
}

} // namespace flanker::detail
