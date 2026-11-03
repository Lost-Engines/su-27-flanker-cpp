#pragma once
#include <cstdint>
#include <filesystem>
#include <vector>
#include "io/binary.h"

namespace flanker {

class executable {
public:
  explicit executable(std::filesystem::path const &path);
  bytes read(uint32_t address, size_t count) const;
  uint32_t base() const;

private:
  struct section {
    uint32_t address{0};
    uint32_t extent{0};
    uint32_t offset{0};
    uint32_t stored{0};
  };
  bytes data;
  std::vector<section> sections;
  uint32_t image_base{0};
};

} // namespace flanker
