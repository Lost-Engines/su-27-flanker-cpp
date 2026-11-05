#pragma once
#include <filesystem>
#include <map>
#include <string>
#include "io/binary.h"

namespace flanker {

class resource_bank {
public:
  explicit resource_bank(std::filesystem::path const &directory);
  bytes const &at(std::string const &name) const;
  std::map<std::string, bytes> const &members() const;

private:
  std::map<std::string, bytes> contents;
};

} // namespace flanker
