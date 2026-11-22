#pragma once
#include "simulation/detail/world_state.h"

namespace flanker::network {

class remote_aircraft {
public:
  remote_aircraft(simulation::detail::world_state &world, uint32_t address)
    : e{world},
      a{address} {}
  void initialise();
  int32_t tick();
  void move(bool fine = true);
  void event(int16_t code);
private:
  simulation::detail::world_state &e;
  uint32_t a;
};

} // namespace flanker::network
