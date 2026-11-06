#include <algorithm>
#include <iostream>
#include "gui/widgets.h"
#include "resources/game_data.h"

namespace {
void require(bool const value,char const *const message) { if(!value) { throw std::runtime_error{message}; } }
}
auto main(int const argc,char const *const *const argv)->int {
  try {
    if(argc != 2) { throw std::invalid_argument{"expected bundled assets"}; }
    flanker::game_data const data{argv[1]}; auto const &r{data.editor_ui};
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
    std::cout << r.dialogs.size() << " original dialogs, " << r.bitmaps.size() << " bitmaps, " << r.shortcuts.size() << " shortcuts; edit, accept/cancel and disabled-control checks passed\n";
  } catch(std::exception const &error) { std::cerr << error.what() << '\n'; return EXIT_FAILURE; }
  return EXIT_SUCCESS;
}
