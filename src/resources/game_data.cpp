#include "game_data.h"

namespace flanker {
namespace {

std::filesystem::path checked_image(std::filesystem::path const &directory) {
  auto const path{find_file(directory, "fsim.lbb")};
  auto const data{read_file(path)};
  uint64_t fingerprint{14695981039346656037ULL};
  for(auto const value : data) {
    fingerprint = (fingerprint ^ value) * 1099511628211ULL;
  }
  if(data.size() != 565248 || fingerprint != 0x7cab4b519d65f2cfULL) {
    throw format_error{"this renderer currently requires Squadron Commander's Edition 1.5 FSIM.LBB"};
  }
  return path;
}

} // namespace

game_data::game_data(std::filesystem::path const &directory,bool const legacy_terrain,bool const alternate_terrain)
  : image{checked_image(directory)}, shapes_archive{read_file(find_file(directory, "shplib.lbb"))}, maps_archive{read_file(find_file(directory, legacy_terrain ? "map0.lbb" : "map.lbb"))}, cockpit_archive{read_file(find_file(directory, "fs.lbb"))}, legacy_terrain{legacy_terrain}, alternate_terrain{alternate_terrain} {
  /// The layout fingerprint selects the recovered table addresses, not executable code.
  for(auto const &[name, data] : shapes_archive.members()) {
    if(name.ends_with(".ssh")) {
      models.emplace(name.substr(0, name.size() - 4), shape{data, name});
    }
  }
  for(auto const &[name, data] : maps_archive.members()) {
    if(name.ends_with(".map")) {
      terrain.emplace(name, decode_terrain(data, name,alternate_terrain));
    }
  }
  auto const &raw{shapes_archive.at("shplib.bin")};
  binary_view const records{raw, "shape registry"};
  records.require(raw.size() % 29 == 0, "incomplete registry record");
  for(size_t i{0}; i < raw.size() / 29; ++i) {
    auto name{records.string(i * 29, 9)};
    if(auto const end{name.find('\0')}; end != std::string::npos) {
      name.resize(end);
    }
    name = lower_ascii(name);
    if(models.contains(name)) {
      registry.emplace(static_cast<uint16_t>(i + 1), name);
      auto &entry{metadata.at(i + 1)};
      for(size_t j{0}; j < 3; ++j) { entry.extents[j] = records.read<int16_t>(i * 29 + 9 + j * 2); }
      entry.radius = records.read<int16_t>(i * 29 + 15);
      entry.field_02 = records.read<int16_t>(i * 29 + 17);
      entry.maximum_distance = records.read<int16_t>(i * 29 + 19);
      entry.flags = records.read<uint16_t>(i * 29 + 21);
      for(size_t j{0}; j < 6; ++j) {
        entry.remaining[j] = records.read<uint8_t>(i * 29 + 23 + j);
      }
    }
  }
  auto const sine_bytes{image.read(0x462454, trigonometry.size() * 2)};
  binary_view const table{sine_bytes};
  for(size_t i{0}; i < trigonometry.size(); ++i) {
    trigonometry[i] = table.read<uint16_t>(i * 2);
  }
  auto const colours{image.read(0x47e380, 236 * 3)};
  for(size_t i{0}; i < 236; ++i) {
    palette[i] = {colours[i * 3], colours[i * 3 + 1], colours[i * 3 + 2]};
  }
}

void game_data::select_terrain(std::filesystem::path const &directory,bool const legacy,bool const alternate) {
  if(legacy == legacy_terrain && alternate == alternate_terrain) { return; }
  archive replacement{read_file(find_file(directory,legacy ? "map0.lbb" : "map.lbb"))};
  std::map<std::string,terrain_tile> decoded;
  for(auto const &[name,raw] : replacement.members()) { if(name.ends_with(".map")) { decoded.emplace(name,decode_terrain(raw,name,alternate)); } }
  maps_archive = std::move(replacement); terrain = std::move(decoded); legacy_terrain = legacy; alternate_terrain = alternate;
}

} // namespace flanker
