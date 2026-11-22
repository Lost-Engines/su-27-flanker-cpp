#pragma once
#include "resources/mission.h"

namespace flanker::editor {
uint32_t permissions(uint8_t classification);
uint16_t classify_object(uint16_t flags, uint16_t kind, uint8_t side, uint8_t leader, uint8_t mission_side, uint8_t classification);
bytes encode_password(std::string_view password);
bool declassify(mission &value, std::string_view password);
void classify(mission &value, uint8_t classification, std::string_view password);
} // namespace flanker::editor
