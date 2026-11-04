#pragma once
#include "simulation/detail/world_state.h"
#include "math/attitude.h"

namespace flanker::simulation::detail {

class player_sensors {
public:
  explicit player_sensors(world_state &world, uint32_t state = 0x481b80);
  std::function<bool(uint32_t)> visible = [](uint32_t) -> bool { throw format_error{"sensor terrain visibility is not connected"}; };
  std::function<void(actor_event const &)> notify = [](auto const &) { throw format_error{"sensor event delivery is not connected"}; };
  std::function<void()> scan_complete = [] { throw format_error{"sensor scan notification is not connected"}; };
  void geometry(uint32_t target);
  void angles(bool level);
  void search();
  void close_combat_search();
  void track();
  void air_launch_solution();
  void clear_contacts();
  void clear_radar();
  void clear_infrared();
  void reset_track();
  void reset_weapon();
  void weapon_direction();
  uint16_t select_slot(int32_t index);
  uint16_t select_class(int32_t code);
  bool next_weapon();
  void cycle_weapon();
  void default_weapon();
  void mode_changed();
private:
  world_state &e;
  uint32_t s;
  sine_table sin;
  angle_table atan;
  template<typename type = int32_t> type get(uint32_t offset) const { return e.get<type>(s + offset); }
  template<typename type = int32_t> void put(uint32_t offset, int64_t value) { e.put<type>(s + offset, value); }
  int contacts() const;
  int slots() const;
  void clear_references();
  void emit(uint32_t actor, int16_t code, int16_t value = 0);
  int32_t radar(uint32_t actor, int32_t range, bool ignore_ecm) const;
  int32_t infrared(uint32_t actor) const;
};

} // namespace flanker::simulation::detail
