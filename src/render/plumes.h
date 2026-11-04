#pragma once
#include "render/types.h"

namespace flanker {

struct smoke_plume {
  vector3i position{};
  int16_t radius{0};
  int32_t age{0};
  bool attached{false};
  vector3s velocity{};
  basis3s basis{identity_basis()};
};

struct plume_disc {
  point2s centre{};
  int16_t radius{0};
  int16_t pattern{0};
  int16_t colours{0};
  int16_t depth{0};
};

std::vector<plume_disc> project_plume(smoke_plume const &plume, view_context const &view, model_transform const &camera);
std::vector<point2s> plume_outline(plume_disc const &disc);

} // namespace flanker
