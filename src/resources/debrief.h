#pragma once
#include <array>
#include <map>
#include <optional>
#include "io/address_space.h"

namespace flanker {

struct debrief_event {
  uint32_t tick{0};
  uint16_t flags{0};
  uint16_t side{0};
  int16_t actor_class{0};
  int16_t model{0};
  int16_t identifier{0};
  int16_t related{0};
  bool operator==(debrief_event const &) const = default;
};

struct debrief_log {
  std::array<uint8_t, 39> header{};
  std::string title;
  std::vector<debrief_event> events;
};

debrief_event make_debrief_event(address_space const &state, uint16_t flags, uint32_t actor, int16_t actor_class, int16_t related);
bytes encode_debrief(debrief_log const &log);
debrief_log decode_debrief(std::span<uint8_t const> data);

struct debrief_participant {
  size_t event{0};
  std::array<int16_t, 8> counts{};
  bool operator==(debrief_participant const &) const = default;
};
struct debrief_row {
  size_t owner{0};
  std::optional<size_t> weapon;
  std::optional<size_t> target;
  bool operator==(debrief_row const &) const = default;
};
struct debrief_results {
  std::map<int16_t, debrief_participant> participants;
  std::vector<int16_t> team;
  std::vector<debrief_row> rows;
  std::array<int32_t, 8> totals{};
};
struct debrief_filter {
  int side{5};                                                                 // 0..4: side, 5: all.
  int initiator{2};                                                            // Player, flight, all.
  int status{0};                                                               // All, hit, destroyed, expired missile.
};

debrief_results associate_debrief(std::span<debrief_event const> events, std::span<uint8_t const> categories, uint8_t mission_side, debrief_filter filter = {});

} // namespace flanker
