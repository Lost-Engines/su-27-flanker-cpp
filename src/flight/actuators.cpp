#include "actuators.h"
#include "math/fixed.h"

namespace flanker::flight {

actuators actuators::initialise(uint16_t const mask, int32_t const tick, actuator_values const &limits) {
  actuators result;
  result.desired = mask & 127;
  result.tick = tick;
  for(size_t i{0}; i < limits.size(); ++i) {
    result.values[i] = (mask & (1U << i)) ? limits[i] : 0;
  }
  return result;
}

void actuators::update(int32_t const current_tick, actuator_values const &limits) {
  if(changing & 127) {
    int32_t const elapsed{narrow32(int64_t{current_tick} - tick)};
    if(elapsed == 0) {
      return;
    }
    if(elapsed < 0 || elapsed > 80) {
      *this = initialise(desired, current_tick, limits);
      return;
    }
    for(size_t i{0}; i < limits.size(); ++i) {
      uint16_t const bit{static_cast<uint16_t>(1U << i)};
      if(!(changing & bit)) {
        continue;
      }
      if(desired & bit) {
        values[i] = narrow16(values[i] + elapsed);
        if(values[i] >= limits[i]) {
          values[i] = limits[i];
          changing &= static_cast<uint16_t>(~bit);
        }
      } else if(elapsed < values[i]) {
        values[i] = narrow16(values[i] - elapsed);
      } else {
        values[i] = 0;
        changing &= static_cast<uint16_t>(~bit);
      }
    }
  }
  tick = current_tick;
}

void actuators::change(actuator_change const operation, uint16_t const mask, int32_t const current_tick, actuator_values const &limits) {
  update(current_tick, limits);
  if(operation == actuator_change::replace) {
    changing = 127;
    desired = mask & 127;
    return;
  }
  changing |= mask & 127;
  switch(operation) {
  case actuator_change::set:
    desired |= mask;
    break;
  case actuator_change::clear:
    desired &= static_cast<uint16_t>(~mask);
    break;
  case actuator_change::toggle:
    desired ^= mask;
    break;
  case actuator_change::replace:
    break;
  }
  if(changing & 127) {
    changing |= 32768;
  }
}

} // namespace flanker::flight
