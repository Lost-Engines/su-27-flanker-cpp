#pragma once
#include <string>
#include "flight/input.h"
#include "platform/window.h"
#include "resources/game_data.h"
#include "resources/font.h"

namespace flanker {
struct game_settings {
  bool joystick{false}, mirrors{false}, smooth{false};
  int sound{0}, detail{3}, device_index{-1}, dead_zone{2};
  std::string device_guid,device_name;
  std::array<int,4> axes{0,1,-1,-1};
  std::array<bool,4> invert{false,false,false,true};
  std::array<int16_t,3> centres{};
  std::array<uint16_t,4> buttons{1,16,2,32};
  flight::joystick_profile profile() const;
};
game_settings load_settings();
void save_settings(game_settings const &settings);
bool calibrate_joystick(game_settings &settings);
std::optional<flight::joystick_sample> sample_joystick(game_settings const &settings);

class settings_menu {
public:
  enum class action { none, apply, cancel };
  settings_menu(game_data const &data,game_settings const &current);
  action update(window const &input);
  void draw(framebuffer &target) const;
  game_settings value;
private:
  bitmap_font small,large;
  int selection{0};
  std::string notice;
  void change(int direction);
  void calibrate();
};
} // namespace flanker
