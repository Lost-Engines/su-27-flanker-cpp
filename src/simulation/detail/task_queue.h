#pragma once
#include "simulation/detail/world_state.h"

namespace flanker::simulation::detail {

/// Original unsigned deadlines and insertion order, including equal deadlines.
class task_queue {
public:
  explicit task_queue(world_state &world);
  std::function<uint32_t(uint32_t)> run;
  std::function<void(uint32_t)> release;
  void schedule(uint32_t task, uint32_t delay);
  void advance();
  uint32_t next_deadline() const;
private:
  world_state &e;
};

} // namespace flanker::simulation::detail
