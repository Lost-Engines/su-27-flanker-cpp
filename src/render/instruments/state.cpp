#include "state.h"

namespace flanker::instruments {

state::state(data_tables const &image) : address_space{image} {
  blocks.emplace(0x462000, image.read(0x462000, 0x4000));
  blocks.emplace(0x47e200, bytes(0x800));
  blocks.emplace(0x481b60, bytes(0x7d0));
  blocks.emplace(0x482dc8, bytes(0x360));
  blocks.emplace(0x484d90, bytes(12));
}

} // namespace flanker::instruments
