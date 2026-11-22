#include "special_views.h"
#include "tactical_map.h"

namespace flanker::detail {
void enter_special_view(address_space &e, uint32_t const controller) {
  if(controller == launch_clock_controller) {
    if(!(e.get<uint8_t>(0x482860) & 1)) {
      e.put<uint8_t>(0x462ba0, 1);
    }
    e.put<uint16_t>(0x51aee4, e.get<uint16_t>(0x51aee4) | 0x8000);
  } else if(controller == tactical_map_state::controller) {
    e.put<uint16_t>(0x51aee4, e.get<uint16_t>(0x51aee4) | 0x8000);
    auto const flags{e.get<uint8_t>(tactical_map_state::flags_address)};
    e.put<uint8_t>(tactical_map_state::flags_address, ((flags | 3) & ~32U) | (e.get<uint8_t>(0x48236e) & 8 ? 32 : 0));
    e.put<uint32_t>(0x47baac, e.get<uint32_t>(0x47baac) | 64);
  }
}
void leave_special_view(address_space &e, uint32_t const controller) {
  if(controller == launch_clock_controller) {
    e.put<uint8_t>(0x462ba0, 0);
    e.put<uint16_t>(0x51aee4, e.get<uint16_t>(0x51aee4) & 0x7fff);
  } else if(controller == tactical_map_state::controller) {
    e.put<uint16_t>(0x51aee4, e.get<uint16_t>(0x51aee4) & 0x7fff);
    e.put<uint8_t>(tactical_map_state::flags_address, e.get<uint8_t>(tactical_map_state::flags_address) & ~1U);
    e.put<uint32_t>(0x47baac, e.get<uint32_t>(0x47baac) & ~64U);
    e.put<uint32_t>(0x4654f8, e.get<uint32_t>(0x4654f8) + 1U);
  }
}
void repeat_special_view(address_space &e, uint32_t const controller) {
  if(controller == tactical_map_state::controller && (e.get<uint32_t>(0x462da0) & 0x3c) && !(e.get<uint8_t>(0x482860) & 1)) {
    e.put<uint8_t>(0x462ba0, !e.get<uint8_t>(0x462ba0));
  }
}
} // namespace flanker::detail
