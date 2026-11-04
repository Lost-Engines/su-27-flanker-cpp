#pragma once
#include "platform/network_peer.h"
#include "platform/window.h"
#include "resources/game_data.h"
#include "resources/font.h"

namespace flanker {
class network_menu {
public:
  enum class action { none, connect, cancel };
  explicit network_menu(game_data const &data);
  action update(window const &input);
  void draw(framebuffer &target) const;
  peer_options value() const;
  std::string notice;
private:
  bitmap_font small,large;
  bool host{true};
  int selection{0};
  std::array<std::string,3> fields{"", "10325", "10325"};
};
}
