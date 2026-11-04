#include "shared_contacts.h"

namespace flanker::simulation::detail {

void report_shared_contact(world_state &e, angle_table const &angles, uint32_t const country, uint32_t const target, uint16_t const flags, contact_recorder const &record_contact) {
  int32_t const count{e.get(country + 1)}; if(count < 0 || count > 40) { throw format_error{"invalid shared contact count"}; }
  uint32_t entry{country + 5}; int32_t remaining{count}; int16_t const identifier{e.get<int16_t>(target + 0x10)}; bool existing{false};
  while(remaining > 0) {
    if(entry >= country + 885) { throw format_error{"shared contact list has fewer entries than declared"}; } int16_t const other{e.get<int16_t>(entry)};
    if(other == identifier) { existing = true; break; } if(other) { --remaining; } entry += 22;
  }
  if(!existing) {
    if(count >= 40) { return; } e.put(country + 1, count + 1); entry = country + 5;
    while(e.get<int16_t>(entry)) { entry += 22; if(entry >= country + 885) { throw format_error{"shared contact list is full"}; } }
    e.put<int16_t>(entry, identifier);
  }
  e.put(entry + 2, e.get(0x462b70)); e.set_vector(entry + 6, e.vector<int32_t>(target + 0x25)); e.put<uint16_t>(entry + 18, existing ? e.get<uint16_t>(entry + 18) | flags : flags);
  e.put<uint8_t>(target + 0x8b, e.get<uint8_t>(target + 0x8b) | (1U << (e.get<uint8_t>(country) & 7)));
  if(!existing && !(e.get<uint8_t>(country) & 128) && (e.get(0x482860) & 4)) { record_contact(identifier, e.get<uint8_t>(target + 0x8b)); }
  if(flags & 8) { e.put<uint16_t>(entry + 20, angle_atan2(-e.get<int16_t>(target + 0x99), e.get<int16_t>(target + 0x95), angles) & 16383); }
  else if(!existing) { e.put<uint16_t>(entry + 20, 0); }
}

} // namespace flanker::simulation::detail
