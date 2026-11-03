#include "mission.h"
#include <algorithm>
#include <utility>

namespace flanker {

mission decode_mission(std::span<uint8_t const> const data) {
  /// Keep every record and the replay tail, including fields not used by flight yet.
  binary_view const file{data, "mission"};
  binary_reader reader{file};
  mission result;
  auto const magic{[&] {
    auto const value{reader.take(4)};
    return std::string{value.begin(), value.end()};
  }};
  result.format = magic();
  if(result.format == ".mit") {
    result.recording_source = reader.counted_string();
    result.format = magic();
  }
  bool const legacy{result.format == ".mis"};
  file.require(legacy || result.format == "FM10" || result.format == "FM11" || result.format == "FM12" || result.format == "FM15", "unsupported format");
  if(!legacy) {
    auto const header{reader.take(reader.read<uint16_t>())};
    file.require(header.size() == result.header.size(), "incorrect header size");
    std::copy(header.begin(), header.end(), result.header.begin());
    result.title = reader.counted_string();
    result.briefing = reader.counted_string();
  } else {
    result.title = "Demo mission";
  }
  for(;;) {
    auto const length{reader.read<uint16_t>()};
    if(length == 0) {
      break;
    }
    auto const raw{reader.take(length)};
    binary_reader record{binary_view{raw, "mission record"}};
    auto const kind{record.read<uint16_t>()};
    result.records.push_back({kind, bytes{raw.begin() + 2, raw.end()}});
    if(kind == 1) {
      aircraft_definition aircraft;
      aircraft.flags = record.read<uint16_t>();
      aircraft.side = record.read<uint8_t>();
      aircraft.type = record.read<uint8_t>();
      aircraft.wing_size_index = record.read<uint8_t>();
      aircraft.sortie = record.read<uint8_t>();
      auto const route_count{record.read<uint8_t>()};
      auto const payload_count{record.read<uint8_t>()};
      file.require(route_count <= 32 && payload_count <= 12, "aircraft route or payload exceeds bounds");
      for(auto &skill : aircraft.skills) {
        skill = legacy ? 1 : record.read<uint8_t>();
      }
      aircraft.fuel = record.read<uint32_t>();
      aircraft.start_tick = record.read<uint32_t>();
      for(size_t i{0}; i < payload_count; ++i) {
        aircraft.payloads.push_back({record.read<uint16_t>(), record.read<uint16_t>()});
      }
      for(size_t i{0}; i < route_count; ++i) {
        waypoint point;
        for(auto &value : point.position) {
          value = record.read<int32_t>();
        }
        point.speed = record.read<int16_t>();
        point.command = record.read<uint16_t>();
        point.argument = record.read<uint16_t>();
        aircraft.route.push_back(point);
      }
      if(result.format == "FM15") {
        aircraft.initial_waypoint = record.read<uint16_t>();
      }
      result.aircraft.push_back(std::move(aircraft));
    } else {
      size_t const size{record.remaining()};
      switch(kind) {
      case 2: file.require(size == (legacy ? 18 : 21), "surface unit length"); break;
      case 4: file.require(!legacy || size == 12, "legacy point length"); break;
      case 8: file.require(size == 10, "map reference length"); break;
      case 10: file.require(size == 52, "weather length"); break;
      case 12: file.require(size == 13, "point length"); break;
      case 21: file.require(size == 20, "navigation record length"); break;
      case 22: file.require(size == 20, "scenery record length"); break;
      default: break;
      }
      record.take(size);
    }
    record.done();
  }
  auto const tail{reader.take(reader.remaining())};
  file.require(tail.empty() || tail.size() >= 2, "truncated recording tail");
  result.recording.assign(tail.begin(), tail.end());
  return result;
}

} // namespace flanker
