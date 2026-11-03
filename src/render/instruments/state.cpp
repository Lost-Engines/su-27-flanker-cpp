#include "state.h"

namespace flanker::instruments {

state::state(executable const &image) : image{image} {
  blocks.emplace(0x462000, image.read(0x462000, 0x4000));
  blocks.emplace(0x47e200, bytes(0x800));
  blocks.emplace(0x481b60, bytes(0x7d0));
}

} // namespace flanker::instruments
