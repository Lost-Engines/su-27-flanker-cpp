#pragma once
#include "session_commands.h"

namespace flanker::network {

class session_flow {
public:
  session_flow(simulation::detail::world_state &state, actor_codec &codec, actor_replication &actors,
    session_commands &commands, session_clock &clock, session_outbox &outbox)
    : e{state},
      codec{codec},
      actors{actors},
      commands{commands},
      clock{clock},
      outbox{outbox} {}
  std::function<void(session_packet const &)> send;
  std::function<void()> service;
  std::function<bool(uint8_t)> peer_active;
  std::function<size_t(uint8_t)> pending;
  std::function<void(uint32_t, uint32_t)> schedule_contacts;
  void receive(uint8_t sender, uint32_t received_at, std::span<uint8_t const> payload);
  void update();
  void join_step(uint8_t peer);
  void broadcast_contacts();
private:
  simulation::detail::world_state &e;
  actor_codec &codec;
  actor_replication &actors;
  session_commands &commands;
  session_clock &clock;
  session_outbox &outbox;
  void snapshot(uint8_t peer);
};

} // namespace flanker::network
