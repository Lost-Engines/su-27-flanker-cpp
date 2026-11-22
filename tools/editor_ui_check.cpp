#include <algorithm>
#include <iostream>
#include "gui/widgets.h"
#include "resources/game_data.h"
#include "resources/mission.h"

namespace {
void require(bool const value, char const *const message) {
  if(!value) {
    throw std::runtime_error{message};
  }
}
void line_ending_checks(flanker::gui::resources const &resources, std::string briefing, std::filesystem::path const &captures) {
  using flanker::gui::black;
  using flanker::gui::dialog;
  using flanker::gui::painter;
  using flanker::gui::palette;
  auto const original{briefing};
  std::erase(briefing, '\r');                                                  // AIR1's original text uses CRLF throughout.
  for(auto const &lf : {std::string{"ABCD\n\nEFGH IJKL\nMNOP\n"}, briefing}) {
    for(auto ending : {"\r\n", "\r"}) {
      std::string text;
      for(char ch : lf) {
        if(ch == '\n') {
          text += ending;
        } else {
          text += ch;
        }
      }
      for(int scroll : {0, 2, 8}) {
        flanker::framebuffer reference;
        flanker::framebuffer actual;
        painter a{reference};
        painter b{actual};
        for(int width : {24, 63}) {
          reference.clear(0);
          actual.clear(0);
          a.paragraph({10, 10, width, 200}, lf, black, scroll);
          b.paragraph({10, 10, width, 200}, text, black, scroll);
          require(actual.pixels == reference.pixels, "paragraph line endings changed wrapping or drew control glyphs");
        }
        dialog open{resources, 117};
        open.get(3175).value = "Airmanship";
        auto &description{open.get(3176)};
        description.scroll = scroll;
        description.value = lf;
        reference.clear(0);
        open.draw(a);
        description.value = text;
        actual.clear(0);
        open.draw(b);
        require(actual.pixels == reference.pixels, "mission description line endings changed its rendered pixels");
        require(description.value == text, "drawing a description changed its stored text");
      }
    }
  }
  if(!captures.empty()) {
    dialog open{resources, 117};
    open.get(3170).value = "air1.mis";
    open.get(3175).value = "Airmanship";
    open.get(3176).value = original;
    flanker::framebuffer frame;
    painter p{frame};
    open.draw(p);
    std::filesystem::create_directories(captures);
    frame.save_ppm(captures / "airmanship-briefing.ppm", palette({}));
  }
}
void dos_visual_checks(flanker::gui::resources const &resources, std::filesystem::path const &captures) {
  using flanker::gui::dialog;
  using flanker::gui::painter;
  using flanker::gui::palette;
  using flanker::gui::rectangle;
  flanker::framebuffer frame;
  painter p{frame};
  // RGB FNV-1a hashes from DOSBox 0.74-3, DOS 1.1 MISSEDIT.LBB at 640x480.
  // These reference pixels were captured independently of the C++ painter.
  auto match{[&](rectangle r, uint64_t const expected){
    auto const colours{palette({})};
    uint64_t hash{14695981039346656037ULL};
    for(int y{r.y}; y < r.y + r.height; ++y) {
      for(int x{r.x}; x < r.x + r.width; ++x) {
        auto const &colour{colours[frame.pixels.at(static_cast<size_t>(y * frame.width + x))]};
        for(auto channel : {colour.red, colour.green, colour.blue}) {
          hash = (hash ^ channel) * 1099511628211ULL;
        }
      }
    }
    require(hash == expected, "control pixels differ from the DOS reference");
  }};
  auto capture{[&](char const *name){
    if(!captures.empty()) {
      std::filesystem::create_directories(captures);
      frame.save_ppm(captures / (std::string{name} + ".ppm"), palette({}));
    }
  }};
  dialog open{resources, 117};
  require(open.area.x == 92 && open.area.y == 106 && open.area.width == 455 && open.area.height == 283, "DOS Open dialog geometry changed");
  open.get(3170).value = "C:\\SU27\\MISSION\\";
  open.get(3171).items = {"[..]", "air1.mis", "air2.mis", "air3.mis", "air4.mis", "air5.mis", "air6.mis", "general1.mis", "general2.mis", "general3.mis"};
  for(int i{0}; i < 24; ++i) {
    open.get(3171).items.push_back("mission.mis");
  }
  open.get(3177).items = {"[-c-]"};
  open.get(3173).items = {"All Flanker missions"};
  open.get(561).enabled = false;
  open.get(3175).definition.style |= 0x800;
  open.set_focus(3170);
  frame.clear(0);
  open.draw(p);
  capture("dos-open");
  match({94, 108, 451, 15}, 0xb84f4065f281fba0ULL);                            // Title bar and close glyph.
  match({100, 129, 77, 12}, 0x39b5ef357650470bULL);                            // Font and mnemonic.
  match({380, 357, 75, 21}, 0x1122eaca1d53dfcbULL);                            // Button borders and label.
  match({100, 360, 189, 18}, 0xa53f2c6d128be6a5ULL);                           // DOS combo presentation.
  dialog weather{resources, 107};
  for(auto const &[id, text] : std::initializer_list<std::pair<int, std::string>>{{1100, "1013"}, {1002, "20"}, {1007, "2000"}, {1017, "0"}, {1018, "0"}, {1021, "0"}, {1022, "0"}, {1025, "0"}, {1026, "0"}, {1027, "0"}}) {
    weather.get(id).value = text;
  }
  weather.get(1004).items = {"Clear"};
  weather.get(1007).enabled = false;
  weather.set_focus(1100);
  frame.clear(0);
  weather.draw(p);
  capture("dos-weather");
  match({184, 89, 271, 15}, 0xc6c7d8bae1ca02bdULL);
  match({209, 170, 66, 18}, 0x87030e9b6b72f1bbULL);
  match({284, 378, 74, 21}, 0xdde6fbfde0ed2e0bULL);                            // Odd dialog-unit width rounds up.
  match({225, 215, 50, 12}, 0x2ea964e0fa7fccc5ULL);
}
void scrollbar_checks(flanker::gui::resources const &resources) {
  using flanker::gui::dialog;
  using flanker::gui::input;
  using flanker::gui::light;
  using flanker::gui::painter;
  using flanker::gui::white;
  dialog open{resources, 117};
  auto &list{open.get(3171)};
  open.set_focus(3171);
  for(int i{0}; i < 100; ++i) {
    list.items.push_back("Mission " + std::to_string(i));
  }
  auto const r{open.rect(list)};
  int const x{r.x + r.width - 8};
  int const top{r.y + 15};
  int const bottom{r.y + r.height - 16};
  int const rows{(r.height - 4) / 12};
  int const maximum{100 - rows};
  flanker::framebuffer frame;
  painter paint{frame};
  // Locate the visible thumb in the painted track, independently of hit testing.
  auto thumb{[&]{
    open.draw(paint);
    int first{-1};
    int last{-1};
    for(int y{top}; y <= bottom; ++y) {
      if(frame.pixels.at(static_cast<size_t>(y * frame.width + x)) != light) {
        if(first < 0) {
          first = y;
        }
        last = y;
      }
    }
    require(first >= top && last - first >= 7 && last - first < bottom - top, "scrollbar thumb missing or fills the track");
    return std::array{first, last};
  }};
  auto click{[&](int y){
    input e;
    e.x = x;
    e.y = y;
    e.clicked = e.down = true;
    auto const result{open.update(e)};
    require(!result.activated && !result.changed, "scrollbar click selected or opened a mission");
  }};
  auto release{[&]{open.update(input{});}};
  require(thumb()[0] == top, "initial scrollbar thumb is not at the top");
  input wheel;
  wheel.x = x;
  wheel.y = top + 1;
  wheel.wheel = -2;
  open.update(wheel);
  require(list.scroll == 6 && thumb()[0] > top, "wheel did not move the list and thumb together");
  click(r.y + 5);
  release();
  require(list.scroll == 5, "up arrow should scroll one row");
  click(r.y + r.height - 6);
  release();
  require(list.scroll == 6, "down arrow should scroll one row");
  click(bottom);
  release();
  require(list.scroll == 6 + rows, "track below the thumb should page down");
  click(top);
  release();
  require(list.scroll == 6, "track above the thumb should page up");
  auto start{thumb()};
  int const grab{(start[0] + start[1]) / 2};
  click(grab);
  input drag;
  drag.down = true;
  drag.x = r.x - 20;
  drag.y = r.y + r.height + 100;
  open.update(drag);
  require(list.scroll == maximum && thumb()[1] == bottom, "drag outside the list did not reach its last full page");
  require(list.selection == 0, "scrolling changed the selected mission");
  drag.y = (top + bottom) / 2;
  open.update(drag);
  require(list.scroll > maximum / 3 && list.scroll < maximum * 2 / 3, "thumb drag does not track intermediate positions");
  drag.y = r.y - 100;
  open.update(drag);
  require(list.scroll == 0 && thumb()[0] == top, "drag above the list did not reach the first page");
  release();
  drag.y = bottom;
  open.update(drag);
  require(list.scroll == 0, "released thumb kept dragging");
  list.enabled = false;
  open.update(wheel);
  click(r.y + r.height - 6);
  release();
  require(list.scroll == 0, "disabled list scrolled");
  list.enabled = true;
  input key;
  key.keys = {GLFW_KEY_PAGE_DOWN};
  for(int i{0}; i < 100; ++i) {
    open.update(key);
  }
  require(list.selection == 99 && list.scroll == maximum && thumb()[1] == bottom, "keyboard scrolling left the thumb or last page out of bounds");
  // Lists that fit have no invisible scrollbar interception at their right edge.
  list.items.resize(3);
  list.scroll = list.selection = 0;
  input row;
  row.clicked = true;
  row.x = x;
  row.y = r.y + 2 + 12 + 3;
  row.time = 10;
  require(open.update(row).changed == 3171 && list.selection == 1, "short list has an invisible scrollbar hit area");
  open.draw(paint);
  require(frame.pixels.at(static_cast<size_t>((top + 12) * frame.width + x)) == white, "short list still draws a scrollbar");
  list.items.clear();
  list.scroll = list.selection = 0;
  open.draw(paint);
  require(!open.update(row).changed && list.scroll == 0, "empty list scroll interaction changed state");
}
} // anonymous namespace
auto main(int const argc, char const *const *const argv)->int {
  try {
    if(argc < 2 || argc > 3) {
      throw std::invalid_argument{"expected bundled assets [capture directory]"};
    }
    flanker::game_data const data{argv[1]};
    auto const &r{data.editor_ui};
    line_ending_checks(r, flanker::decode_mission(flanker::read_file(std::filesystem::path{argv[1]} / "mission/air1.mis")).briefing, argc == 3 ? std::filesystem::path{argv[2]} : std::filesystem::path{});
    scrollbar_checks(r);
    dos_visual_checks(r, argc == 3 ? std::filesystem::path{argv[2]} : std::filesystem::path{});
    require(r.dialogs.size() == 35 && r.bitmaps.size() == 114 && r.menu.size() == 6, "incomplete SCE frontend resources");
    auto const find_key{[&](int key, int command){
      return std::ranges::any_of(r.shortcuts, [&](auto const &a){return (a.flags & 8) && a.key == key && a.command == command;});
    }};
    require(find_key('O', 57601) && find_key('F', 32720) && find_key('N', 57600), "original accelerators were decoded incorrectly");
    flanker::gui::dialog d{r, 102};
    require(d.get(1012).definition.bounds.width == 283 && d.get(1012).definition.bounds.height == 149, "briefing layout changed");
    d.get(1011).value = "Before";
    d.set_focus(1011);
    flanker::gui::input e;
    e.characters = {'A', 'f', 't', 'e', 'r'};
    d.update(e);
    require(d.get(1011).value == "After", "selected edit text not replaced");
    d.set_focus(1012);
    e = {};
    e.ctrl = true;
    e.keys = {GLFW_KEY_V};
    e.paste = "First line\r\nSecond line";
    d.update(e);
    require(d.get(1012).value == "First line\nSecond line", "multiline clipboard paste lost line breaks");
    e = {};
    e.keys = {GLFW_KEY_HOME};
    d.update(e);
    e.characters = {'X'};
    e.keys.clear();
    d.update(e);
    require(d.get(1012).value == "First line\nXSecond line", "Home did not move to the start of the current line");
    // Scroll the long briefing through its visible scrollbar without editing it.
    auto &briefing{d.get(1012)};
    briefing.value.clear();
    for(int i{0}; i < 60; ++i) {
      briefing.value += "Briefing line\n";
    }
    auto const text_box{d.rect(briefing)};
    e = {};
    e.clicked = e.down = true;
    e.x = text_box.x + text_box.width - 8;
    e.y = text_box.y + text_box.height - 8;
    auto const scroll_event{d.update(e)};
    require(briefing.scroll == 1 && !scroll_event.activated && !scroll_event.changed, "briefing scrollbar did not scroll without editing");
    e = {};
    e.x = text_box.x + 5;
    e.y = text_box.y + 5;
    e.wheel = -100;
    d.update(e);
    require(briefing.scroll > 1 && briefing.scroll < 60, "briefing wheel scrolled past the final page");
    d.set_focus(1011);
    e = {};
    e.keys = {GLFW_KEY_ENTER};
    require(d.update(e).activated == 1, "Enter did not accept the dialog");
    e.keys = {GLFW_KEY_ESCAPE};
    require(d.update(e).activated == 2, "Escape did not cancel the dialog");
    flanker::gui::dialog skills{r, 125};
    auto &c{skills.get(3096)};
    c.enabled = false;
    auto const box{skills.rect(c)};
    e = {};
    e.clicked = true;
    e.x = box.x + 2;
    e.y = box.y + 2;
    skills.update(e);
    require(!c.checked, "disabled checkbox changed");
    c.enabled = true;
    require(skills.update(e).changed == 3096 && c.checked, "checkbox did not toggle");
    flanker::gui::menu_bar menus{r};
    e = {};
    e.alt = true;
    e.keys = {GLFW_KEY_F};
    menus.update(e);
    e.alt = false;
    e.keys = {GLFW_KEY_G};
    menus.update(e);
    e.keys = {GLFW_KEY_J};
    require(menus.update(e) == 32704, "keyboard navigation through Program Setup lost Joystick command");
    flanker::bitmap_font const font{data.cockpit_resources.at("font6x8.fnt")};
    flanker::framebuffer frame;
    flanker::gui::painter paint{frame};
    for(auto const &[id, definition] : r.dialogs) {
      flanker::gui::dialog sample{r, id};
      sample.draw(paint);
    }
    std::cout << r.dialogs.size() << " original dialogs, " << r.bitmaps.size() << " bitmaps, " << r.shortcuts.size() << " shortcuts; scrollbar, edit, accept/cancel and disabled-control checks passed\n";
  } catch(std::exception const &error) {
    std::cerr << error.what() << '\n';
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
