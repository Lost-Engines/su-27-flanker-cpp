#pragma once
#include <cstdint>
#include <span>

namespace flanker {
uint16_t crc16(std::span<uint8_t const> data);
} // namespace flanker
