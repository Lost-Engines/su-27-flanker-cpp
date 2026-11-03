#include "binary.h"
#include <algorithm>
#include <fstream>
#include <utility>

namespace flanker {

binary_view::binary_view(std::span<uint8_t const> const data, std::string name)
  : data{data}, name{std::move(name)} {
}

size_t binary_view::size() const {
  return data.size();
}

std::span<uint8_t const> binary_view::range(size_t const offset, size_t const count) const {
  require(offset <= data.size() && count <= data.size() - offset, "truncated or out-of-bounds record");
  return data.subspan(offset, count);
}

std::string binary_view::string(size_t const offset, size_t const count) const {
  auto const value{range(offset, count)};
  return {value.begin(), value.end()};
}

std::string binary_view::terminated_string(size_t const offset) const {
  auto const value{range(offset, size() - std::min(offset, size()))};
  auto const end{std::find(value.begin(), value.end(), 0)};
  require(end != value.end(), "unterminated string");
  return {value.begin(), end};
}

void binary_view::require(bool const condition, std::string const &message) const {
  if(!condition) {
    throw format_error{name + ": " + message};
  }
}

binary_reader::binary_reader(binary_view source) : source{std::move(source)} {
}

std::span<uint8_t const> binary_reader::take(size_t const count) {
  auto const result{source.range(cursor, count)};
  cursor += count;
  return result;
}

std::string binary_reader::counted_string() {
  auto const value{take(read<uint16_t>())};
  return {value.begin(), value.end()};
}

size_t binary_reader::position() const {
  return cursor;
}

size_t binary_reader::remaining() const {
  return source.size() - cursor;
}

void binary_reader::done() const {
  source.require(cursor == source.size(), "trailing record data");
}

bytes read_file(std::filesystem::path const &path, size_t const maximum_size) {
  /// Bound allocations before reading untrusted installation files.
  std::ifstream stream{path, std::ios::binary | std::ios::ate};
  if(!stream) {
    throw format_error{"cannot open " + path.string()};
  }
  auto const length{stream.tellg()};
  if(length < 0 || static_cast<uint64_t>(length) > maximum_size) {
    throw format_error{"unsupported file size: " + path.string()};
  }
  bytes result(static_cast<size_t>(length));
  stream.seekg(0);
  if(!stream.read(reinterpret_cast<char *>(result.data()), static_cast<std::streamsize>(result.size()))) {
    throw format_error{"cannot read " + path.string()};
  }
  return result;
}

std::string lower_ascii(std::string text) {
  for(auto &character : text) {
    if(character >= 'A' && character <= 'Z') {
      character = static_cast<char>(character + ('a' - 'A'));
    }
  }
  return text;
}

std::filesystem::path find_file(std::filesystem::path const &directory, std::string const &name) {
  auto const wanted{lower_ascii(name)};
  for(auto const &entry : std::filesystem::directory_iterator{directory}) {
    if(entry.is_regular_file() && lower_ascii(entry.path().filename().string()) == wanted) {
      return entry.path();
    }
  }
  throw format_error{"missing " + name + " in " + directory.string()};
}

} // namespace flanker
