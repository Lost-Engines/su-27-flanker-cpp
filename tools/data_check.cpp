#include <filesystem>
#include <iostream>
#include <string>
#include "io/binary.h"
#include "resources/archive.h"
#include "resources/image.h"
#include "resources/mission.h"
#include "resources/shape.h"
#include "resources/terrain.h"

int main(int const argc, char const *const *const argv) {
  if(argc != 2) {
    std::cerr << "usage: flanker_data_check INSTALLATION\n";
    return 2;
  }
  try {
    size_t archives{0}, members{0}, models{0}, nodes{0}, vertices{0}, surfaces{0}, warnings{0};
    size_t tiles{0}, terrain_nodes{0}, placements{0}, meshes{0};
    size_t missions{0}, aircraft{0}, routes{0}, recordings{0}, images{0}, opaque_pixels{0};
    uint64_t checksum{14695981039346656037ULL};
    for(auto const &entry : std::filesystem::recursive_directory_iterator{argv[1]}) {
      if(!entry.is_regular_file()) {
        continue;
      }
      auto const extension{flanker::lower_ascii(entry.path().extension().string())};
      if(extension == ".lbb") {
        auto const data{flanker::read_file(entry.path())};
        if(data.size() >= 2 && data[0] == 'M' && data[1] == 'Z') {
          continue;
        }
        flanker::archive const archive{data, entry.path().string()};
        ++archives;
        members += archive.members().size();
        for(auto const &[name, content] : archive.members()) {
          for(auto const value : content) {
            checksum = (checksum ^ value) * 1099511628211ULL;
          }
          if(name.ends_with(".map")) {
            auto const tile{flanker::decode_terrain(content, name)};
            ++tiles;
            auto const count{[&](this auto const &self, flanker::terrain_node const &node) -> void {
              ++terrain_nodes;
              placements += node.placements.size();
              meshes += node.kind == 0x2006;
              for(auto const &child : node.children) {
                self(child);
              }
            }};
            if(tile.geometry) {
              count(*tile.geometry);
            }
            for(auto const &cell : tile.cells) {
              if(cell.geometry) { count(*cell.geometry); }
              if(cell.placements) { count(*cell.placements); }
            }
          }
          if(name.ends_with(".ssh")) {
            flanker::shape const model{content, name};
            ++models;
            nodes += model.nodes.size();
            warnings += model.warnings.size();
            for(auto const &[offset, node] : model.nodes) {
              static_cast<void>(offset);
              vertices += node.vertices.size();
              surfaces += node.surfaces.size();
            }
          }
        }
      } else if(extension == ".mis" || extension == ".mit") {
        auto const data{flanker::read_file(entry.path())};
        flanker::mission mission;
        try {
          mission = flanker::decode_mission(data);
        } catch(flanker::format_error const &error) {
          /// Four distributed bonus files were damaged by LF-to-CRLF conversion.
          flanker::bytes repaired;
          for(size_t i{0}; i < data.size(); ++i) {
            if(data[i] == '\r' && i + 1 < data.size() && data[i + 1] == '\n') {
              continue;
            }
            repaired.push_back(data[i]);
          }
          flanker::bytes round_trip;
          for(auto const value : repaired) {
            if(value == '\n') {
              round_trip.push_back('\r');
            }
            round_trip.push_back(value);
          }
          if(repaired == data || round_trip != data) {
            throw flanker::format_error{entry.path().string() + ": " + error.what()};
          }
          mission = flanker::decode_mission(repaired);
          std::cerr << "recovered newline damage in memory: " << entry.path() << '\n';
        }
        ++missions;
        aircraft += mission.aircraft.size();
        recordings += !mission.recording.empty();
        for(auto const &definition : mission.aircraft) {
          routes += definition.route.size();
        }
      } else if(extension == ".img") {
        auto const data{flanker::read_file(entry.path())};
        flanker::binary_view const source{data};
        auto const magic{source.read<uint16_t>(0)};
        if(magic != 0x149 && magic != 0x249) {
          continue;
        }
        auto const image{flanker::decode_image(data)};
        ++images;
        for(auto const coverage : image.coverage) {
          opaque_pixels += coverage != 0;
        }
      }
    }
    if(archives == 0) {
      throw flanker::format_error{"no resource archives in the selected directory"};
    }
    std::cout << "archives=" << archives << " members=" << members << " models=" << models
      << " nodes=" << nodes << " vertices=" << vertices << " surfaces=" << surfaces
      << " warnings=" << warnings << " missions=" << missions << " aircraft=" << aircraft
      << " waypoints=" << routes << " recordings=" << recordings << " images=" << images
      << " tiles=" << tiles << " terrain_nodes=" << terrain_nodes << " placements=" << placements << " meshes=" << meshes
      << " opaque_pixels=" << opaque_pixels << " payload_fnv=" << std::hex << checksum << '\n';
  } catch(std::exception const &error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
  return 0;
}
