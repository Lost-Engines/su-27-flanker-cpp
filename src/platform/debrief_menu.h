#pragma once
#include "gui/widgets.h"
#include "resources/debrief.h"
#include "resources/game_data.h"

namespace flanker {
class debrief_menu {
public:
  debrief_menu(game_data const &data, debrief_log const &log);
  auto update(window const &input)->bool;
  void draw(framebuffer &target) const;
private:
  gui::dialog dialog;
  debrief_log log;
  debrief_results results;
  debrief_filter filter;
  std::array<uint8_t, 363> categories{};
  std::array<std::string, 363> names;
  void refresh();
  auto name(debrief_event const &event) const->std::string;
};
} // namespace flanker
