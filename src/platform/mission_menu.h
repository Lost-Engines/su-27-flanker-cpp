#pragma once
#include "platform/window.h"
#include "resources/game_data.h"
#include "resources/mission.h"
#include "resources/font.h"

namespace flanker {

struct mission_choice {
  std::filesystem::path path;
  mission scenario;
  bool saved{false};
  bool authored{false};
};

// A portable entry point to the original missions and briefings. The original
// Windows editor supplied this shell; simulation permissions stay in the data.
class mission_menu {
public:
  enum class action { none, fly, replay, network, options, edit, create, quit };
  mission_menu(game_data const &data,std::filesystem::path const &directory);
  action update(window const &input);
  void reload();
  void draw(framebuffer &target) const;
  mission_choice const &selected() const;
  size_t size() const;
  bool mirrors{false};
private:
  std::filesystem::path directory;
  std::string recording_note;
  bool replay_available{false};
  bitmap_font small;
  bitmap_font large;
  std::vector<mission_choice> choices;
  std::vector<size_t> filtered;
  std::vector<std::string> briefing;
  size_t selection{0}, scroll{0}, text_scroll{0};
  int category{0};
  void filter();
  void move(int amount);
  void prepare();
};
} // namespace flanker
