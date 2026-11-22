#pragma once
#include "math/fixed.h"
#include "resources/mission.h"

namespace flanker::simulation {
// Live missions pass through the Windows editor before reaching FSIM. Playback
// consumes the recorded engine input directly and must skip this preparation.
mission prepare_live_mission(mission const &source, sine_table const &table);
}
