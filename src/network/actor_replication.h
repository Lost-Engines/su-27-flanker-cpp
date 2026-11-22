#pragma once
#include "actor_codec.h"
#include "session_protocol.h"

namespace flanker::network {

actor_layout network_layout(address_space const &state, uint32_t actor);
// Allocation and constructors only: no registration or packet consumption.
uint32_t create_remote_actor(simulation::detail::world_state &state, uint8_t type);

class actor_replication {
public:
  actor_replication(simulation::detail::world_state &state, actor_codec &codec, session_outbox &outbox)
    : e{state},
      codec{codec},
      outbox{outbox} {}
  std::function<void(uint32_t)> missile_trail;
  std::function<void(uint16_t, uint32_t)> defer_activation;
  std::function<void(uint32_t)> move_fine;
  void connect_registry();
  void receive(uint8_t owner, uint16_t identifier, binary_reader &input);
  void send_update(uint32_t actor, bool reliable);
  void activate(uint16_t identifier);
private:
  simulation::detail::world_state &e;
  actor_codec &codec;
  session_outbox &outbox;
};

} // namespace flanker::network
