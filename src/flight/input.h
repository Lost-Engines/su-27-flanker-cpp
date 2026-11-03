#pragma once
#include <array>
#include <cstdint>

namespace flanker::flight {

struct controls {
  int16_t pitch{0};
  int16_t roll{0};
  int16_t rudder{0};
  int16_t throttle{0};
  int16_t trim_roll{0};
  int16_t trim_pitch{0};
  int16_t trim_rudder{0};
  uint16_t held{0};
  uint16_t trim_held{0};
  int16_t left_throttle{0};
  int16_t right_throttle{0};
  int16_t pitch_step{8};
  int16_t pitch_acceleration{0};

  void update();
};

int16_t joystick_response(std::array<int16_t, 4> calibration, int16_t value);

} // namespace flanker::flight
