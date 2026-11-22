#pragma once
#include <map>
#include <string>
#include <vector>
#include "io/binary.h"

namespace flanker::gui {
struct rectangle {
  int x{}, y{}, width{}, height{};
  auto contains(int px,int py) const->bool {
    return px >= x && py >= y && px < x + width && py < y + height;
  }
};
struct control_definition {
  uint32_t style{};
  rectangle bounds;
  int id{};
  std::string type, text;
};
struct dialog_definition {
  uint32_t style{};
  rectangle bounds;
  std::string title;
  std::vector<control_definition> controls;
};
struct menu_item {
  uint32_t flags{};
  int command{};
  std::string title;
  std::vector<menu_item> children;
};
struct accelerator { int flags{}, key{}, command{}; };
struct artwork { int width{}, height{}; bytes pixels; };
class resources {
public:
  explicit resources(std::span<uint8_t const> source);
  std::map<int,dialog_definition> dialogs;
  std::map<std::string,artwork> bitmaps;
  std::map<std::string,std::map<int,std::vector<std::string>>> lists;
  std::map<int,std::string> strings;
  std::vector<menu_item> menu;
  std::vector<accelerator> shortcuts;
};
} // namespace flanker::gui
