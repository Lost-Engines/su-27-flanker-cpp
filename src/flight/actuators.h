#pragma once
#include <array>
#include <cstdint>

namespace flanker::flight {

using actuator_values = std::array<int16_t, 7>;
enum class actuator_change {
  replace,
  set,
  clear,
  toggle
};

struct actuators {
  uint16_t desired{0};
  uint16_t changing{0};
  int32_t tick{0};
  actuator_values values{};

  static actuators initialise(uint16_t mask, int32_t tick, actuator_values const &limits);
  void update(int32_t tick, actuator_values const &limits);
  void change(actuator_change operation, uint16_t mask, int32_t tick, actuator_values const &limits);
};

} // namespace flanker::flight
