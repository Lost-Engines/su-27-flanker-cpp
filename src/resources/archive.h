#pragma once
#include <cstdint>
#include <map>
#include <span>
#include <string>
#include "io/binary.h"

namespace flanker {

uint16_t crc16(std::span<uint8_t const> data);
bytes archive_xor(std::span<uint8_t const> data);

class archive {
public:
  explicit archive(std::span<uint8_t const> data, std::string const &name = "BSGLIB");
  bytes const &at(std::string const &name) const;
  std::map<std::string, bytes> const &members() const;
  std::string const &version() const;

private:
  std::map<std::string, bytes> contents;
  std::string revision;
};

} // namespace flanker
