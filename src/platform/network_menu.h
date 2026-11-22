#pragma once
#include "platform/network_peer.h"
#include "gui/widgets.h"
#include "resources/game_data.h"

namespace flanker {
class network_menu {
public:
  enum class action {
    none,
    connect,
    cancel
  };
  explicit network_menu(game_data const &data);
  auto update(window const &input)->action;
  void draw(framebuffer &target) const;
  auto value() const->peer_options;
  std::string notice;
private:
  gui::dialog dialog;
  bool host{true};
};
} // namespace flanker
