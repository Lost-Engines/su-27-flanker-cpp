#include "validation.h"
#include <format>
#include "audio/mixer.h"
#include "resources/editor_catalog.h"
#include "resources/font.h"
#include "resources/mission.h"
#include "resources/recording.h"

namespace flanker {

std::string validate_resources(game_data const &data, std::filesystem::path const &directory) {
  /// Decode the complete bundled corpus, including resources used only by the editor or old recordings
  size_t tracks{0};
  size_t complete_tracks{0};
  size_t missions{0};
  size_t recordings{0};
  size_t images{0};
  size_t fonts{0};
  size_t sounds{0};
  size_t legacy_tiles{0};
  editor_catalog const catalogue{data.editor_image};
  for(auto const &aircraft : catalogue.aircraft) {
    if(aircraft.name.empty()) {
      throw format_error{"missing aircraft catalogue label"};
    }
  }
  for(uint32_t i{0}; i < 363; ++i) {
    data.editor_image.read(0x453a3a + i * 27, 1);
    auto const field{data.editor_image.read(0x453a46 + i * 27, 4)};
    if(auto const address{binary_view{field}.read<uint32_t>(0)}) {
      auto const label{data.editor_image.read(address, 128)};
      binary_view{label}.terminated_string(0);
    }
  }
  for(auto const &[name, content] : data.cockpit_resources.members()) {
    if(name.ends_with(".img")) {
      decode_image(content);
      ++images;
    }
    if(name.ends_with(".fnt")) {
      bitmap_font const font{content};
      ++fonts;
    }
    if(name.ends_with(".snd")) {
      if(content.empty()) {
        throw format_error{"empty sound: " + name};
      }
      ++sounds;
    }
  }
  audio::mixer const sound{data};
  resource_bank const legacy{directory / "terrain_legacy"};
  for(auto const &[name, content] : legacy.members()) {
    if(name.ends_with(".map")) {
      decode_terrain(content, name);
      ++legacy_tiles;
    }
  }
  for(auto const &entry : std::filesystem::recursive_directory_iterator{directory / "mission"}) {
    if(!entry.is_regular_file()) {
      continue;
    }
    if(entry.path().extension() == ".mis") {
      auto const mission{decode_mission(read_file(entry.path()))};
      ++missions;
      recordings += !mission.recording.empty();
    } else if(entry.path().extension() == ".trk") {
      auto const mission{decode_mission(read_file(entry.path()))};
      ++tracks;
      try {
        decode_recording(mission.recording);
        ++complete_tracks;
      }
      catch(format_error const &) {
        // Three bonus tracks are truncated on the SCE disc. Preserve their
        // source bytes; the editor reports the format error when Play is used.
        auto const name{entry.path().filename().string()};
        if(name != "me73s27.trk" && name != "spd_rec.trk" && name != "wes's.trk") {
          throw;
        }
      }
    }
  }
  if(missions != 208 || tracks != 118 || complete_tracks != 115 || images < 5 || fonts == 0 || sounds == 0 || data.models.empty() || data.terrain.empty() || legacy_tiles != data.terrain.size()) {
    throw format_error{"incomplete SCE 1.5 resource bundle"};
  }
  return std::format("SCE 1.5 resources: {} models, {} terrain tiles + {} legacy, {} missions ({} embedded recordings), {} tracks ({} complete), {} images, {} fonts, {} sounds, {} aircraft types", data.models.size(), data.terrain.size(), legacy_tiles, missions, recordings, tracks, complete_tracks, images, fonts, sounds, catalogue.aircraft.size());
}

} // namespace flanker
