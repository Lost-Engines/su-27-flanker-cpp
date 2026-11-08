#include <algorithm>
#include <iostream>
#include "gui/widgets.h"
#include "resources/game_data.h"

namespace {
void require(bool const value,char const *const message) { if(!value) { throw std::runtime_error{message}; } }
void scrollbar_checks(flanker::gui::resources const &resources) {
  using namespace flanker::gui;
  dialog open{resources,117}; auto &list{open.get(3171)}; open.set_focus(3171);
  for(int i{0}; i < 100; ++i) { list.items.push_back("Mission " + std::to_string(i)); }
  auto const r{open.rect(list)}; int const x{r.x+r.width-8},top{r.y+15},bottom{r.y+r.height-16};
  int const rows{(r.height-4)/12},maximum{100-rows};
  flanker::framebuffer frame; painter paint{frame};
  // Locate the visible thumb in the painted track, independently of hit testing.
  auto thumb{[&] {
    open.draw(paint); int first{-1},last{-1};
    for(int y{top}; y <= bottom; ++y) {
      if(frame.pixels.at(static_cast<size_t>(y*frame.width+x)) != light) { if(first < 0) { first = y; } last = y; }
    }
    require(first >= top && last-first >= 7 && last-first < bottom-top,"scrollbar thumb missing or fills the track");
    return std::array{first,last};
  }};
  auto click{[&](int y) {
    input e; e.x = x; e.y = y; e.clicked = e.down = true; auto const result{open.update(e)};
    require(!result.activated && !result.changed,"scrollbar click selected or opened a mission");
  }};
  auto release{[&] { open.update(input{}); }};
  require(thumb()[0] == top,"initial scrollbar thumb is not at the top");
  input wheel; wheel.x = x; wheel.y = top+1; wheel.wheel = -2; open.update(wheel);
  require(list.scroll == 6 && thumb()[0] > top,"wheel did not move the list and thumb together");
  click(r.y+5); release(); require(list.scroll == 5,"up arrow should scroll one row");
  click(r.y+r.height-6); release(); require(list.scroll == 6,"down arrow should scroll one row");
  click(bottom); release(); require(list.scroll == 6+rows,"track below the thumb should page down");
  click(top); release(); require(list.scroll == 6,"track above the thumb should page up");
  auto start{thumb()}; int const grab{(start[0]+start[1])/2}; click(grab);
  input drag; drag.down = true; drag.x = r.x-20; drag.y = r.y+r.height+100; open.update(drag);
  require(list.scroll == maximum && thumb()[1] == bottom,"drag outside the list did not reach its last full page");
  require(list.selection == 0,"scrolling changed the selected mission");
  drag.y = (top+bottom)/2; open.update(drag);
  require(list.scroll > maximum/3 && list.scroll < maximum*2/3,"thumb drag does not track intermediate positions");
  drag.y = r.y-100; open.update(drag);
  require(list.scroll == 0 && thumb()[0] == top,"drag above the list did not reach the first page");
  release(); drag.y = bottom; open.update(drag); require(list.scroll == 0,"released thumb kept dragging");
  list.enabled = false; open.update(wheel); click(r.y+r.height-6); release();
  require(list.scroll == 0,"disabled list scrolled"); list.enabled = true;
  input key; key.keys = {GLFW_KEY_PAGE_DOWN};
  for(int i{0}; i < 100; ++i) { open.update(key); }
  require(list.selection == 99 && list.scroll == maximum && thumb()[1] == bottom,"keyboard scrolling left the thumb or last page out of bounds");
  // Lists that fit have no invisible scrollbar interception at their right edge.
  list.items.resize(3); list.scroll = list.selection = 0;
  input row; row.clicked = true; row.x = x; row.y = r.y+2+12+3; row.time = 10;
  require(open.update(row).changed == 3171 && list.selection == 1,"short list has an invisible scrollbar hit area");
  open.draw(paint); require(frame.pixels.at(static_cast<size_t>(top*frame.width+x)) == white,"short list still draws a scrollbar");
  list.items.clear(); list.scroll = list.selection = 0; open.draw(paint);
  require(!open.update(row).changed && list.scroll == 0,"empty list scroll interaction changed state");
}
}
auto main(int const argc,char const *const *const argv)->int {
  try {
    if(argc != 2) { throw std::invalid_argument{"expected bundled assets"}; }
    flanker::game_data const data{argv[1]}; auto const &r{data.editor_ui};
    scrollbar_checks(r);
    require(r.dialogs.size() == 35 && r.bitmaps.size() == 114 && r.menu.size() == 6,"incomplete SCE frontend resources");
    auto const find_key{[&](int key,int command) { return std::ranges::any_of(r.shortcuts,[&](auto const &a) { return (a.flags&8) && a.key == key && a.command == command; }); }};
    require(find_key('O',57601) && find_key('F',32720) && find_key('N',57600),"original accelerators were decoded incorrectly");
    flanker::gui::dialog d{r,102};
    require(d.get(1012).definition.bounds.width == 283 && d.get(1012).definition.bounds.height == 149,"briefing layout changed");
    d.get(1011).value = "Before"; d.set_focus(1011);
    flanker::gui::input e; e.characters = {'A','f','t','e','r'}; d.update(e);
    require(d.get(1011).value == "After","selected edit text not replaced");
    d.set_focus(1012); e = {}; e.ctrl = true; e.keys = {GLFW_KEY_V}; e.paste = "First line\r\nSecond line"; d.update(e);
    require(d.get(1012).value == "First line\nSecond line","multiline clipboard paste lost line breaks");
    e = {}; e.keys = {GLFW_KEY_HOME}; d.update(e); e.characters = {'X'}; e.keys.clear(); d.update(e);
    require(d.get(1012).value == "First line\nXSecond line","Home did not move to the start of the current line");
    d.set_focus(1011);
    e = {}; e.keys = {GLFW_KEY_ENTER}; require(d.update(e).activated == 1,"Enter did not accept the dialog");
    e.keys = {GLFW_KEY_ESCAPE}; require(d.update(e).activated == 2,"Escape did not cancel the dialog");
    flanker::gui::dialog skills{r,125}; auto &c{skills.get(3096)}; c.enabled = false; auto const box{skills.rect(c)};
    e = {}; e.clicked = true; e.x = box.x+2; e.y = box.y+2; skills.update(e); require(!c.checked,"disabled checkbox changed");
    c.enabled = true; require(skills.update(e).changed == 3096 && c.checked,"checkbox did not toggle");
    flanker::gui::menu_bar menus{r};
    e = {}; e.alt = true; e.keys = {GLFW_KEY_F}; menus.update(e);
    e.alt = false; e.keys = {GLFW_KEY_G}; menus.update(e); e.keys = {GLFW_KEY_J};
    require(menus.update(e) == 32704,"keyboard navigation through Program Setup lost Joystick command");
    flanker::bitmap_font const font{data.cockpit_resources.at("font6x8.fnt")}; flanker::framebuffer frame;
    flanker::gui::painter paint{frame};
    for(auto const &[id,definition] : r.dialogs) { flanker::gui::dialog sample{r,id}; sample.draw(paint); }
    std::cout << r.dialogs.size() << " original dialogs, " << r.bitmaps.size() << " bitmaps, " << r.shortcuts.size() << " shortcuts; scrollbar, edit, accept/cancel and disabled-control checks passed\n";
  } catch(std::exception const &error) { std::cerr << error.what() << '\n'; return EXIT_FAILURE; }
  return EXIT_SUCCESS;
}
