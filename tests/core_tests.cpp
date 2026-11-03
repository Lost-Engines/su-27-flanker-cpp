#include <array>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include "io/binary.h"
#include "resources/archive.h"
#include "resources/image.h"
#include "resources/mission.h"
#include "resources/shape.h"

namespace {

void check(bool const condition, std::string const &message) {
  if(!condition) {
    throw std::runtime_error{message};
  }
}

template<typename function_type>
void rejects(function_type const &function, std::string const &message) {
  try {
    function();
  } catch(flanker::format_error const &) {
    return;
  }
  throw std::runtime_error{"accepted invalid " + message};
}

void put(flanker::bytes &data, size_t const offset, uint64_t const value, size_t const size = 2) {
  for(size_t i{0}; i < size; ++i) {
    data.at(offset + i) = static_cast<uint8_t>(value >> (8 * i));
  }
}

flanker::bytes make_archive(bool const encrypted = true) {
  flanker::bytes header{'B', 'S', 'G', 'L', 'I', 'B', static_cast<uint8_t>(encrypted ? '1' : '2'), '.', '0', '0', 1, 0};
  flanker::bytes directory(24, 0);
  directory[0] = 'A';
  put(directory, 14, 3);
  put(directory, 16, 3);
  flanker::bytes const payload{1, 2, 3};
  put(directory, 18, flanker::crc16(payload));
  put(directory, 20, 36, 4);
  auto result{flanker::archive_xor(header)};
  auto const encoded_directory{flanker::archive_xor(directory)};
  auto const encoded_payload{encrypted ? flanker::archive_xor(payload) : payload};
  result.insert(result.end(), encoded_directory.begin(), encoded_directory.end());
  result.insert(result.end(), encoded_payload.begin(), encoded_payload.end());
  return result;
}

void binary_tests() {
  flanker::bytes const data{0, 128, 255, 255, 255, 127};
  flanker::binary_view const view{data};
  check(view.read<int16_t>(0) == -32768, "signed 16-bit decode");
  check(view.read<int32_t>(2) == 2147483647, "signed 32-bit decode");
  rejects([&] { view.range(std::numeric_limits<size_t>::max(), 2); }, "wrapped offset");
  rejects([&] { view.range(1, std::numeric_limits<size_t>::max()); }, "wrapped length");
  rejects([&] { view.read<uint32_t>(4); }, "truncated scalar");
  rejects([&] { view.terminated_string(1); }, "unterminated string");
}

void archive_tests() {
  std::string const text{"123456789"};
  check(flanker::crc16({reinterpret_cast<uint8_t const *>(text.data()), text.size()}) == 0x31c3, "CCITT check vector");
  for(bool const encrypted : {false, true}) {
    auto data{make_archive(encrypted)};
    flanker::archive const archive{data};
    check(archive.at("a") == flanker::bytes({1, 2, 3}), "archive payload");
    check(archive.at("A") == archive.at("a"), "archive case folding");
    for(size_t i{0}; i < data.size(); ++i) {
      rejects([&] { flanker::archive invalid{{data.data(), i}}; }, "truncated archive");
    }
    data.back() ^= 1;
    rejects([&] { flanker::archive invalid{data}; }, "CRC mismatch");
  }
  auto data{make_archive()};
  auto directory{flanker::archive_xor({data.data() + 12, 24})};
  directory[0] = '/';
  auto const encoded{flanker::archive_xor(directory)};
  std::copy(encoded.begin(), encoded.end(), data.begin() + 12);
  rejects([&] { flanker::archive invalid{data}; }, "unsafe archive name");
}

void image_tests() {
  flanker::bytes raw(18, 0);
  put(raw, 0, 0x149);
  put(raw, 2, 2);
  put(raw, 4, 1);
  put(raw, 6, 65535);
  put(raw, 10, 1);
  raw[13] = 200;
  auto const image{flanker::decode_image(raw)};
  check(image.width == 2 && image.origin_x == -1 && image.coverage == flanker::bytes({255, 255}), "raw image and origin");
  check(image.palette[0].red == 200, "full-byte image palette");
  raw.back() = 1;
  rejects([&] { flanker::decode_image(raw); }, "missing palette entry");
  flanker::bytes sparse(31, 0);
  put(sparse, 0, 0x249);
  put(sparse, 2, 3);
  put(sparse, 4, 1);
  put(sparse, 10, 1);
  put(sparse, 16, 24, 4);
  put(sparse, 20, 31, 4);
  put(sparse, 24, 1);
  put(sparse, 26, 1);
  put(sparse, 28, 1);
  auto const decoded{flanker::decode_image(sparse)};
  check(decoded.coverage == flanker::bytes({0, 255, 0}), "sparse transparency");
  for(size_t i{0}; i < sparse.size(); ++i) {
    rejects([&] { flanker::decode_image({sparse.data(), i}); }, "truncated sparse image");
  }
}

void shape_tests() {
  flanker::bytes data(27, 0);
  data[0] = 0x2e;
  put(data, 3, 100);
  flanker::shape const model{data};
  check(model.nodes.size() == 1 && model.nodes.at(0).radius == 100, "empty shape node");
  put(data, 17, 3);
  rejects([&] { flanker::shape invalid{data}; }, "SSH pointer before base");
}

void mission_tests() {
  flanker::bytes data(51, 0);
  data[0] = 'F'; data[1] = 'M'; data[2] = '1'; data[3] = '0';
  put(data, 4, 39);
  auto const mission{flanker::decode_mission(data)};
  check(mission.format == "FM10" && mission.aircraft.empty(), "empty mission");
  for(size_t i{0}; i < data.size(); ++i) {
    rejects([&] { flanker::decode_mission({data.data(), i}); }, "truncated mission");
  }
  data.push_back(13); data.push_back(0);
  check(flanker::decode_mission(data).recording == flanker::bytes({13, 0}), "recording retained separately");
}

} // namespace

int main() {
  try {
    binary_tests();
    archive_tests();
    image_tests();
    shape_tests();
    mission_tests();
    std::cout << "binary formats: passed\n";
  } catch(std::exception const &error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
  return 0;
}
