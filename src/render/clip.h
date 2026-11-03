#pragma once
#include <span>
#include <vector>
#include "render/types.h"

namespace flanker {

std::vector<point2s> clip_project(std::span<clip_point const> points, point2s scales, bool closed);

} // namespace flanker
