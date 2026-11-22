#pragma once
#include <array>
#include "io/binary.h"

namespace flanker {

/// A bounded mutable view of an original data record. Addresses are data offsets,
/// never native pointers or executable code.
class state_record {
public:
  explicit state_record(std::span<uint8_t> data) : data{data} {}
  std::span<uint8_t> data;

  template<typename value_type = int32_t>
  value_type get(size_t offset) const {
    return binary_view{data}.read<value_type>(offset);
  }

  template<typename value_type = int32_t>
  void put(size_t offset, int64_t value) {
    binary_view{data}.range(offset, sizeof(value_type));
    for(size_t i{0}; i < sizeof(value_type); ++i) {
      data[offset + i] = static_cast<uint8_t>(static_cast<uint64_t>(value) >> (i * 8));
    }
  }
};

} // namespace flanker
