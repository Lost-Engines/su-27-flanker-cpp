#include "presentation.h"
#include "simulation/detail/aircraft.h"

namespace flanker::simulation::detail {

void animate_parameters(std::array<int16_t, 128> &p, uint32_t const tick) {
  p[1] = narrow16(int64_t{tick} * -204);
  p[2] = narrow16(int64_t{tick} * -341);
  auto a{tick % 96};
  auto b{tick % 48};
  if(a > 48) {
    a = 96 - a;
  }
  if(b > 24) {
    b = 48 - b;
  }
  p[3] = narrow16(static_cast<int32_t>(a * 4096 / 48) - 2048);
  p[4] = narrow16(b * 2048 / 24);
  p[7] = tick & 16 ? 8 : 31;
}

void prepare_presentation(world_state &e, int16_t const milliseconds) {
  bool const enabled{e.get<int16_t>(0x462ba8) != 0};
  auto a{e.get<uint32_t>(0x482450)};
  for(size_t count{0}; a; a = e.get<uint32_t>(a + 8), ++count) {
    if(count > 65536) {
      throw format_error{"cyclic presentation actor list"};
    }
    if(!(e.get<uint32_t>(a + 0x87) & 0x4000)) {
      continue;
    }
    switch(e.get<uint32_t>(e.get<uint32_t>(a) + 0x2c)) {
    case 0x407c30:
      display_player(e, a, milliseconds, enabled);
      break;
    case 0x434320:
      display_aircraft(e, a, milliseconds, enabled);
      break;
    case 0x417460:
      display_actor(e, a, milliseconds, enabled);
      break;
    default:
      throw format_error{"unknown actor presentation method"};
    }
  }
  std::array<int16_t, 128> parameters{};
  animate_parameters(parameters, e.get<uint32_t>(0x462b70));
  for(uint32_t i : {1U, 2U, 3U, 4U, 7U}) {
    e.put<int16_t>(0x462c88 + i * 2, parameters[i]);
  }
}

} // namespace flanker::simulation::detail
