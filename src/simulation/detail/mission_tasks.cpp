#include "mission_tasks.h"
#include <algorithm>
#include "simulation/detail/actor_reference.h"

namespace flanker::simulation::detail {
void mission_tasks::load_failure(uint32_t const task, std::span<uint8_t const> const payload) {
  if(payload.size() != 10) {
    throw format_error{"invalid scheduled failure record"};
  }
  binary_view const raw{payload};
  e.put<uint32_t>(task, 0x45e5a0);
  e.put<uint16_t>(task + 12, raw.read<uint16_t>(0));
  auto delay{raw.read<uint32_t>(2)};
  if(!delay) {
    delay = uint32_t{random(static_cast<uint16_t>((raw.read<uint32_t>(6) >> 8) + 1))} << 8;
  }
  e.put<uint32_t>(task + 14, delay);
  schedule(task, delay);
}
void mission_tasks::load_target(uint32_t const task, std::span<uint8_t const> const payload) {
  if(payload.size() != 13) {
    throw format_error{"invalid scenery target record"};
  }
  e.put<uint32_t>(task, 0x45e5c0);
  std::ranges::copy(payload, e.mutable_bytes(task + 12, 13).begin());
  auto const node{e.allocate(17)};
  e.put<uint32_t>(node, e.get<uint32_t>(0x464444));
  std::ranges::copy(payload, e.mutable_bytes(node + 4, 13).begin());
  e.put<uint32_t>(0x464444, node);
  schedule(task, 3);
}
uint32_t mission_tasks::failure(uint32_t const task) {
  auto const remaining{e.get<uint32_t>(task + 14)};
  if(remaining > 0x4000) {
    e.put<uint32_t>(task + 14, remaining - 0x4000);
    return 0x4000;
  }
  fail_systems(e.get<uint16_t>(task + 12));
  return 0;
}
uint32_t mission_tasks::target(uint32_t const task) {
  auto const slot{e.allocate_temporary(4)};
  actor_reference held{e, slot};
  select_target(slot, e.vector<int32_t>(task + 13), 96000, 8, 0);
  if(uint32_t const a = held) {
    if(!e.get<uint8_t>(a + 18)) {
      e.put<uint8_t>(a + 18, e.get<uint8_t>(task + 12) == 1 ? e.get<uint8_t>(0x4643fc) : (e.get<uint16_t>(0x4643fc) == 1 ? 2 : 1));
    }
    e.put<uint32_t>(a + 0x87, e.get<uint32_t>(a + 0x87) | 0x40000);
    if(e.get<uint8_t>(0x482860) & 4) {
      if(!record_target) {
        throw format_error{"network scenery assignment is not connected"};
      }
      record_target(e.vector<int32_t>(a + 0x25), e.get<uint8_t>(a + 18));
    }
  }
  return 0;
}
} // namespace flanker::simulation::detail
