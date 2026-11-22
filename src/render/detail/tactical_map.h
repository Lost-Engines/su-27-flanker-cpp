#pragma once
#include <functional>
#include <optional>
#include "math/attitude.h"
#include "io/address_space.h"

namespace flanker::detail {

class tactical_map_state {
public:
  static uint32_t constexpr controller{0x484e20};
  static uint32_t constexpr flags_address{controller + 0x4b02b};
  explicit tactical_map_state(address_space &state);
  void reset();
  void key(int scan_code);
  void click(int x, int y);
  std::optional<std::array<int32_t, 4>> marker(uint32_t actor, uint32_t type);
  std::vector<uint32_t> visible(std::function<uint32_t(int16_t)> const &lookup) const;
private:
  address_space &e;
  angle_table atans;
};
} // namespace flanker::detail
