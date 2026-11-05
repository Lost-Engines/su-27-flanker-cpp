#pragma once
#include <cstdint>
#include <filesystem>
#include <vector>
#include "io/binary.h"

namespace flanker {

class data_tables {
public:
  explicit data_tables(std::filesystem::path const &path);
  explicit data_tables(bytes contents);
  bytes read(uint32_t address, size_t count) const;

private:
  struct section {
    uint32_t address{}, extent{}, stored{};
    size_t offset{};
  };
  bytes data;
  std::vector<section> sections;
};

} // namespace flanker
