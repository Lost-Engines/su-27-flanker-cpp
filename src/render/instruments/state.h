#pragma once
#include "io/address_space.h"

namespace flanker::instruments {

class state : public address_space {
public:
  explicit state(data_tables const &image);
};

} // namespace flanker::instruments
