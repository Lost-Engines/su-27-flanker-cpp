#pragma once
#include "platform/window.h"
#include "resources/debrief.h"
#include "resources/font.h"
#include "resources/game_data.h"

namespace flanker {
class debrief_menu {
public:
  debrief_menu(game_data const &data,std::filesystem::path const &directory,debrief_log const &log);
  bool update(window const &input); // True returns to the paused flight.
  void draw(framebuffer &target) const;
private:
  bitmap_font font, heading;
  debrief_log log;
  debrief_results results;
  debrief_filter filter;
  std::array<uint8_t,363> categories{};
  std::array<std::string,363> names;
  size_t scroll{0};
  bool details{false};
  void refresh();
  std::string name(debrief_event const &event) const;
};
} // namespace flanker
