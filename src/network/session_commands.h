#pragma once
#include "actor_replication.h"

namespace flanker::network {

bool persistent_network_actor(uint32_t actor_class);
void create_session_scenery(simulation::detail::world_state &state, int16_t model, vector3i const &position, int16_t heading, uint8_t side);

// Mission command handlers. Platform UI, loading and gameplay operations are
// injected; the session owns framing, ownership and original field ordering.
class session_commands {
public:
  session_commands(simulation::detail::world_state &state, actor_replication &actors)
    : e{state},
      actors{actors} {}
  std::function<void()> host_left;
  std::function<void()> reset_world;
  std::function<void()> broadcast_clock;
  std::function<void(uint32_t)> seed_random;
  std::function<void(uint32_t)> load_world;
  std::function<void(uint32_t)> set_time;
  std::function<void(uint32_t)> accept_clock;
  std::function<void(uint8_t)> reply_clock;
  std::function<void(uint32_t, int16_t, uint16_t)> direct_damage;
  std::function<void(vector3i const &, int16_t, int16_t, int16_t, uint16_t)> area_damage;
  std::function<void(int16_t, vector3i const &, int16_t, uint8_t)> create_scenery;
  std::function<void(vector3i const &, uint8_t)> mark_scenery;
  std::function<void(uint8_t, uint32_t, uint16_t)> contact_log;
  void receive(binary_reader &input);
  void mark_local_actors();
private:
  simulation::detail::world_state &e;
  actor_replication &actors;
  uint32_t read_string(binary_reader &input);
  void copy(binary_reader &input, uint32_t destination, size_t length);
  void depart();
};

} // namespace flanker::network
