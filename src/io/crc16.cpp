#include "crc16.h"

namespace flanker {

uint16_t crc16(std::span<uint8_t const> const data) {
  /// The original network protocol uses CCITT with an initial register of zero.
  uint16_t value{0};
  for(uint8_t const byte : data) {
    value ^= static_cast<uint16_t>(byte << 8);
    for(int bit{0}; bit < 8; ++bit) {
      value = static_cast<uint16_t>((value << 1) ^ ((value & 0x8000) ? 0x1021 : 0));
    }
  }
  return value;
}

} // namespace flanker
