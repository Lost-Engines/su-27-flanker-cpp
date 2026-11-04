#pragma once
#include "io/address_space.h"

namespace flanker::instruments {

class state : public address_space {
public:
  explicit state(executable const &image);
};

} // namespace flanker::instruments
