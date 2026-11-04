#pragma once
#include <functional>
#include "platform/window.h"
#include "resources/editor_catalog.h"
#include "resources/font.h"
#include "render/world.h"
#include "flight/airports.h"

namespace flanker {
class mission_editor {
public:
  enum class action { none, back, fly };
  mission_editor(game_data const &data,std::filesystem::path const &directory,mission source,bool fresh = false);
  action update(window const &input);
  void draw(framebuffer &target);
  mission const &value() const { return scenario; }
  std::array<rgb,256> palette() const;
private:
  struct field {
    std::string label,value;
    std::function<void(int)> adjust;
    std::function<void(std::string const &)> edit;
    bool enabled{true};
    bool changes_mission{true};
  };
  game_data const &data;
  editor_catalog catalogue;
  std::array<vector3i,6> airports;
  bitmap_font font;
  world_renderer terrain;
  framebuffer map{400,384};
  mission scenario;
  std::vector<mission> history;
  std::vector<field> fields;
  size_t aircraft{0}, waypoint_index{0}, object{0}, selected{0}, scroll{0};
  int page{0}, pending_classification{1};
  std::string classification_password;
  vector3i eye{0xee096,0x4f5857,0x14bd67};
  bool entry_changes{true};
  bool dirty{false}, cached{false}, confirming{false}, typing{false};
  std::optional<point2s> pan_from;
  std::string notice,entry,entry_label;
  std::function<void(std::string const &)> accept_entry;
  void form();
  void checkpoint();
  void validate();
  void add_aircraft();
  void erase_aircraft();
  void add_object(uint16_t kind);
  void save();
  bool allowed(uint32_t mask) const;
  bool route_editable() const;
  std::vector<size_t> objects() const;
  point2s project(vector3i position) const;
  vector3i unproject(int x,int y) const;
  void button(std::string label,std::function<void()> action,bool enabled = true);
  void number(std::string label,int64_t value,int64_t minimum,int64_t maximum,int64_t step,std::function<void(int64_t)> set,bool enabled = true);
  void choices(std::string label,int value,std::vector<std::string> labels,std::function<void(int)> set,bool enabled = true);
  void text(std::string label,std::string value,size_t limit,std::function<void(std::string const &)> set,bool enabled = true);
};
} // namespace flanker
