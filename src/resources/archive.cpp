#include "archive.h"
#include <algorithm>
#include <array>
#include <utility>
#include <vector>

namespace flanker {

uint16_t crc16(std::span<uint8_t const> const data) {
  /// BSGLIB uses CCITT with an initial register of zero.
  uint16_t value{0};
  for(uint8_t const byte : data) {
    value ^= static_cast<uint16_t>(byte << 8);
    for(int bit{0}; bit < 8; ++bit) {
      value = static_cast<uint16_t>((value << 1) ^ ((value & 0x8000) ? 0x1021 : 0));
    }
  }
  return value;
}

bytes archive_xor(std::span<uint8_t const> const data) {
  static auto const key{[] {
    std::array<uint8_t, 512> result;
    for(size_t i{0}; i < 256; ++i) {
      uint8_t const byte{static_cast<uint8_t>(i)};
      auto const value{crc16({&byte, 1})};
      result[i * 2] = static_cast<uint8_t>(value);
      result[i * 2 + 1] = static_cast<uint8_t>(value >> 8);
    }
    return result;
  }()};
  bytes result{data.begin(), data.end()};
  for(size_t i{0}; i < result.size(); ++i) {
    result[i] ^= key[i % key.size()];
  }
  return result;
}

archive::archive(std::span<uint8_t const> const data, std::string const &name) {
  /// Validate every member before exposing any contents to the resource system.
  binary_view const file{data, name};
  auto const header_data{archive_xor(file.range(0, 12))};
  binary_view const header{header_data, name};
  revision = header.string(6, 4);
  file.require(header.string(0, 6) == "BSGLIB" && (revision == "1.00" || revision == "2.00"), "unsupported archive header");
  auto const count{header.read<uint16_t>(10)};
  size_t const directory_end{12 + size_t{count} * 24};
  auto const directory_data{archive_xor(file.range(12, directory_end - 12))};
  binary_view const directory{directory_data, name};
  std::vector<std::pair<size_t, size_t>> spans;
  for(size_t i{0}; i < count; ++i) {
    size_t const entry{i * 24};
    auto member{directory.string(entry, 14)};
    if(auto const end{member.find('\0')}; end != std::string::npos) {
      member.resize(end);
    }
    file.require(!member.empty() && member != "." && member != "..", "invalid member name");
    for(char const character : member) {
      file.require(static_cast<unsigned char>(character) >= 32 && static_cast<unsigned char>(character) < 128 && character != '/' && character != '\\' && character != ':', "unsafe member name");
    }
    member = lower_ascii(member);
    auto const size{directory.read<uint16_t>(entry + 14)};
    auto const stored{directory.read<uint16_t>(entry + 16)};
    auto const checksum{directory.read<uint16_t>(entry + 18)};
    size_t const offset{directory.read<uint32_t>(entry + 20)};
    file.require(size == stored && offset >= directory_end, "unsupported member bounds: " + member);
    auto const payload{file.range(offset, stored)};
    bytes decoded{revision == "1.00" ? archive_xor(payload) : bytes{payload.begin(), payload.end()}};
    file.require(crc16(decoded) == checksum, "CRC mismatch: " + member);
    file.require(contents.emplace(member, std::move(decoded)).second, "duplicate member: " + member);
    spans.emplace_back(offset, offset + stored);
  }
  std::sort(spans.begin(), spans.end());
  for(size_t i{1}; i < spans.size(); ++i) {
    file.require(spans[i].first >= spans[i - 1].second, "overlapping members");
  }
}

bytes const &archive::at(std::string const &name) const {
  auto const found{contents.find(lower_ascii(name))};
  if(found == contents.end()) {
    throw format_error{"archive member not found: " + name};
  }
  return found->second;
}

std::map<std::string, bytes> const &archive::members() const {
  return contents;
}

std::string const &archive::version() const {
  return revision;
}

} // namespace flanker
