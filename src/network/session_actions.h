#pragma once
#include "math/attitude.h"
#include "session_protocol.h"

namespace flanker::network {

// Gameplay notifications; callers apply the original session/ownership gates.
class session_actions {
public:
  session_actions(address_space &state, session_outbox &outbox)
    : e{state},
      outbox{outbox} {}
  void contact(int16_t identifier, uint8_t mask);
  void mark_scenery(vector3i const &position, uint8_t side);
  void retire(uint16_t identifier);
  void direct_damage(uint16_t identifier, int16_t power, uint16_t source);
  void area_damage(vector3i const &position, int16_t power, int16_t radius, int16_t kind, uint16_t source);
private:
  address_space &e;
  session_outbox &outbox;
  void command(bytes const &body);
};

} // namespace flanker::network
