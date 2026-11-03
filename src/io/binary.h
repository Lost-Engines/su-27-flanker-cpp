#pragma once
#include <bit>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

namespace flanker {

using bytes = std::vector<uint8_t>;

class format_error : public std::runtime_error {
public:
  using std::runtime_error::runtime_error;
};

class binary_view {
public:
  explicit binary_view(std::span<uint8_t const> data, std::string name = "data");
  size_t size() const;
  std::span<uint8_t const> range(size_t offset, size_t count) const;
  std::string string(size_t offset, size_t count) const;
  std::string terminated_string(size_t offset) const;
  void require(bool condition, std::string const &message) const;

  template<typename value_type>
  value_type read(size_t const offset) const {
    /// Decode little-endian scalars without alignment or aliasing assumptions.
    static_assert(std::is_integral_v<value_type> || std::is_same_v<value_type, float>);
    static_assert(sizeof(value_type) <= sizeof(uint64_t));
    auto const source{range(offset, sizeof(value_type))};
    uint64_t result{0};
    for(size_t i{0}; i < source.size(); ++i) {
      result |= uint64_t{source[i]} << (8 * i);
    }
    if constexpr(std::is_same_v<value_type, float>) {
      return std::bit_cast<float>(static_cast<uint32_t>(result));
    } else {
      using unsigned_type = std::make_unsigned_t<value_type>;
      return std::bit_cast<value_type>(static_cast<unsigned_type>(result));
    }
  }

private:
  std::span<uint8_t const> data;
  std::string name;
};

class binary_reader {
public:
  explicit binary_reader(binary_view source);
  std::span<uint8_t const> take(size_t count);
  std::string counted_string();
  size_t position() const;
  size_t remaining() const;
  void done() const;

  template<typename value_type>
  value_type read() {
    auto const value{source.read<value_type>(cursor)};
    cursor += sizeof(value_type);
    return value;
  }

private:
  binary_view source;
  size_t cursor{0};
};

bytes read_file(std::filesystem::path const &path, size_t maximum_size = 64U * 1024U * 1024U);
std::string lower_ascii(std::string text);
std::filesystem::path find_file(std::filesystem::path const &directory, std::string const &name);

} // namespace flanker
