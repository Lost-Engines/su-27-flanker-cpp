#include "input.h"
#include <algorithm>
#include "math/fixed.h"

namespace flanker::flight {
namespace {

int16_t spring_axis(int16_t const value, int16_t const trim, uint16_t const held, uint16_t const positive, uint16_t const negative) {
  if(held & (positive | negative)) {
    auto v{narrow16(value - trim)};
    if(held & positive) { v = narrow16(v + 128); }
    if(held & negative) { v = narrow16(v - 128); }
    return static_cast<int16_t>(std::clamp(int{narrow16(v + trim)}, -4096, 4096));
  }
  if(value != trim) {
    auto v{narrow16(value - trim)};
    v = v > 4096 ? narrow16(v - 4096) : v < -4096 ? narrow16(v + 4096) : 0;
    return static_cast<int16_t>(std::clamp(int{narrow16(v + trim)}, -4096, 4096));
  }
  return value;
}

} // namespace

int16_t joystick_response(std::array<int16_t, 4> const calibration, int16_t const value) {
  auto const [centre, dead_zone, negative_range, positive_range]{calibration};
  int16_t const delta{narrow16(value - centre)};
  if(delta > dead_zone) {
    auto const amount{narrow16(delta - dead_zone)};
    if(amount > positive_range) { return 4096; }
    auto const q{narrow16(divide(amount * 4096, positive_range) * 2)};
    return narrow16(q * q >> 14);
  }
  if(delta + dead_zone < 0) {
    auto const amount{narrow16(-narrow16(delta + dead_zone))};
    if(amount > negative_range) { return -4096; }
    auto const q{narrow16(divide(amount * 4096, negative_range) * 2)};
    return narrow16(-(q * q >> 14));
  }
  return 0;
}

void controls::update() {
  /// Advance once per simulation tick; keyboard pitch acceleration is not a frame delta.
  if(trim_held & 63) {
    std::array<int16_t *, 3> const trims{&trim_roll, &trim_pitch, &trim_rudder};
    for(size_t i{0}; i < trims.size(); ++i) {
      auto &value{*trims[i]};
      if(trim_held & (1U << (i * 2))) { value = narrow16(value + 16); }
      if(trim_held & (2U << (i * 2))) { value = narrow16(value - 16); }
      value = static_cast<int16_t>(std::clamp(int{value}, -2048, 2048));
    }
  }
  if(held & 12) {
    trim_pitch = 0;
    if(held & 4) { pitch = narrow16(std::min(4096, pitch + pitch_step)); }
    if(held & 8) { pitch = narrow16(std::max(-4096, pitch - pitch_step)); }
    pitch_acceleration = narrow16(pitch_acceleration + 1);
    pitch_step = narrow16(std::min(250, int{narrow16(pitch_step + pitch_acceleration)}));
  } else {
    pitch_step = 8; pitch_acceleration = 0;
  }
  roll = spring_axis(roll, trim_roll, held, 1, 2);
  rudder = spring_axis(rudder, trim_rudder, held, 64, 128);
  if(held & 48) {
    if(held & 16) { throttle = narrow16(std::min(4096, throttle + 32)); }
    if(held & 32) { throttle = narrow16(std::max(0, throttle - 32)); }
    left_throttle = throttle; right_throttle = throttle;
  }
}

} // namespace flanker::flight
