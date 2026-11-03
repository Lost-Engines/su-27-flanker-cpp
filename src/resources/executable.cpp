#include "executable.h"
#include <algorithm>

namespace flanker {

executable::executable(std::filesystem::path const &path) : data{read_file(path)} {
  /// Read original constant tables as data; never load or execute the binary.
  binary_view const file{data, path.string()};
  file.require(file.string(0, 2) == "MZ", "not an executable");
  size_t const pe{file.read<uint32_t>(0x3c)};
  file.require(file.string(pe, 4) == std::string{"PE\0\0", 4}, "not a PE image");
  file.require(file.read<uint16_t>(pe + 4) == 0x14c && file.read<uint16_t>(pe + 24) == 0x10b, "not an x86 PE32 image");
  auto const count{file.read<uint16_t>(pe + 6)};
  size_t const optional_size{file.read<uint16_t>(pe + 20)};
  file.require(optional_size >= 96, "truncated optional header");
  image_base = file.read<uint32_t>(pe + 52);
  for(size_t i{0}; i < count; ++i) {
    size_t const at{pe + 24 + optional_size + 40 * i};
    section const value{file.read<uint32_t>(at + 12), std::max(file.read<uint32_t>(at + 8), file.read<uint32_t>(at + 16)), file.read<uint32_t>(at + 20), file.read<uint32_t>(at + 16)};
    file.range(value.offset, value.stored);
    sections.push_back(value);
  }
}

bytes executable::read(uint32_t const address, size_t const count) const {
  if(address < image_base) {
    throw format_error{"table address precedes image"};
  }
  uint32_t const relative{address - image_base};
  for(auto const &value : sections) {
    if(relative >= value.address && relative - value.address <= value.extent && count <= value.extent - (relative - value.address)) {
      size_t const delta{relative - value.address};
      bytes result(count, 0);
      if(delta < value.stored) {
        auto const length{std::min(count, value.stored - delta)};
        std::copy_n(data.data() + value.offset + delta, length, result.begin());
      }
      return result;
    }
  }
  throw format_error{"table lies outside executable sections"};
}

uint32_t executable::base() const {
  return image_base;
}

} // namespace flanker
