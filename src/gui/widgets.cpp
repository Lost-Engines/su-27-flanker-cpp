#include "widgets.h"
#include <algorithm>
#include <cctype>
#include <cmath>

namespace flanker::gui {
namespace {
auto clean(std::string const &value)->std::string {
  std::string result;
  for(size_t i{0}; i < value.size(); ++i) {
    if(value[i] == '&') { if(i+1 < value.size() && value[i+1] == '&') { result += '&'; ++i; } }
    else if(value[i] == '\t') { break; }
    else { result += value[i]; }
  }
  return result;
}
auto mnemonic(std::string const &value)->int {
  for(size_t i{0}; i+1 < value.size(); ++i) { if(value[i] == '&' && value[i+1] != '&') { return std::toupper(static_cast<unsigned char>(value[i+1])); } }
  return 0;
}
auto interactive(control const &c)->bool {
  return c.visible && c.enabled && c.definition.id != 65535 && c.definition.type != "#130" && (c.definition.style & 15) != 7;
}
auto row_height(menu_item const &item)->int { return item.title.empty() ? 7 : 19; }
auto menu_height(std::vector<menu_item> const &items)->int {
  int h{4}; for(auto const &item : items) { h += row_height(item); } return h;
}
auto menu_width(std::vector<menu_item> const &items)->int {
  int w{100};
  for(auto const &item : items) {
    auto const tab{item.title.find('\t')};
    w = std::max(w,painter::width(item.title)+(tab == std::string::npos ? 0 : painter::width(item.title.substr(tab+1)))+56);
  }
  return w;
}
}
auto palette(std::array<rgb,256> source)->std::array<rgb,256> {
  source[face] = {192,192,192}; source[white] = {255,255,255}; source[shadow] = {128,128,128}; source[black] = {0,0,0}; source[navy] = {0,0,128}; source[dark] = {64,64,64}; source[light] = {223,223,223}; return source;
}
auto input::pressed(int const key) const->bool { return std::ranges::find(keys,key) != keys.end(); }
auto input::read(window const &source)->input {
  input result;
  if(auto const p{source.pointer()}) { result.x = (*p)[0]; result.y = (*p)[1]; }
  result.clicked = source.clicked; result.wheel = source.wheel_delta; result.time = glfwGetTime();
  result.down = glfwGetMouseButton(source.get(),GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
  result.right = glfwGetMouseButton(source.get(),GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
  result.ctrl = source.held(GLFW_KEY_LEFT_CONTROL) || source.held(GLFW_KEY_RIGHT_CONTROL);
  result.shift = source.held(GLFW_KEY_LEFT_SHIFT) || source.held(GLFW_KEY_RIGHT_SHIFT);
  result.alt = source.held(GLFW_KEY_LEFT_ALT) || source.held(GLFW_KEY_RIGHT_ALT);
  for(auto const &key : source.keys) { if(key.action != GLFW_RELEASE) { result.keys.push_back(key.key); } }
  result.characters = source.characters;
  return result;
}
painter::painter(framebuffer &target,bitmap_font const &font) : target{target},font{font} {}
void painter::fill(rectangle const r,uint8_t const colour) {
  int const x{std::clamp(r.x,0,target.width)},end{std::clamp(r.x+r.width,0,target.width)};
  if(end <= x) { return; }
  for(int y{std::max(0,r.y)}; y < std::min(target.height,r.y+r.height); ++y) { target.fill(static_cast<size_t>(y*target.width+x),static_cast<size_t>(end-x),colour); }
}
void painter::line(int const x,int const y,int const x2,int const y2,uint8_t const colour) {
  target.line({narrow16(x-target.origin[0]),narrow16(y-target.origin[1])},{narrow16(x2-target.origin[0]),narrow16(y2-target.origin[1])},colour);
}
void painter::edge(rectangle const r,bool const sunken) {
  auto const hi{sunken ? shadow : white},lo{sunken ? white : shadow};
  line(r.x,r.y,r.x+r.width-1,r.y,hi); line(r.x,r.y,r.x,r.y+r.height-1,hi);
  line(r.x+r.width-1,r.y,r.x+r.width-1,r.y+r.height-1,lo); line(r.x,r.y+r.height-1,r.x+r.width-1,r.y+r.height-1,lo);
}
auto painter::width(std::string const &value)->int { return static_cast<int>(clean(value).size())*6; }
void painter::text(int const x,int const y,std::string const &value,uint8_t const colour,int const max_width) {
  auto s{clean(value)}; if(max_width <= 0) { return; } s.resize(std::min(s.size(),static_cast<size_t>(max_width/6)));
  font.draw(target,x,y,s,colour);
  int column{0};
  for(size_t i{0}; i < value.size() && column*6 < max_width; ++i) {
    if(value[i] == '&' && i+1 < value.size() && value[i+1] != '&') { line(x+column*6,y+9,x+column*6+4,y+9,colour); }
    else { ++column; if(value[i] == '&') { ++i; } }
  }
}
void painter::paragraph(rectangle const r,std::string const &value,uint8_t const colour,int const scroll) {
  int const columns{std::max(1,r.width/6)}; std::vector<std::string> lines;
  std::string line;
  for(char ch : value) {
    if(ch == '\r') { continue; }
    if(ch == '\n') { lines.push_back(line); line.clear(); continue; }
    if(static_cast<int>(line.size()) >= columns) {
      auto const at{line.find_last_of(' ')};
      if(at != std::string::npos && at > line.size()/2) { lines.push_back(line.substr(0,at)); line.erase(0,at+1); }
      else { lines.push_back(line); line.clear(); }
    }
    line += ch;
  }
  lines.push_back(line);
  for(int i{std::max(0,scroll)},y{r.y}; i < static_cast<int>(lines.size()) && y+8 <= r.y+r.height; ++i,y+=12) { font.draw(target,r.x,y,lines[static_cast<size_t>(i)],colour); }
}
void painter::button(rectangle const r,std::string const &label,bool const enabled,bool const pressed,bool const focus) {
  fill(r,face); edge(r,pressed); edge({r.x+1,r.y+1,r.width-2,r.height-2},pressed);
  int const x{r.x+(r.width-width(label))/2+(pressed ? 1 : 0)},y{r.y+(r.height-8)/2+(pressed ? 1 : 0)};
  text(x,y,label,enabled ? black : shadow,r.width-4);
  if(focus) { for(int j{r.x+3}; j < r.x+r.width-3; j+=2) { fill({j,r.y+3,1,1},black); fill({j,r.y+r.height-4,1,1},black); } }
}
void painter::image(artwork const &a,int const x,int const y,int const source_x,int width) {
  if(!width) { width = a.width-source_x; }
  target.colour_pixels.resize(target.pixels.size()); target.colour_coverage.resize(target.pixels.size());
  for(int row{0}; row < a.height; ++row) { for(int col{0}; col < width && col+source_x < a.width; ++col) {
    if(x+col < 0 || x+col >= target.width || y+row < 0 || y+row >= target.height || col+source_x < 0) { continue; }
    size_t const from{static_cast<size_t>(row*a.width+col+source_x)*3},to{static_cast<size_t>((y+row)*target.width+x+col)};
    auto const r{a.pixels[from]},g{a.pixels[from+1]},b{a.pixels[from+2]};
    if(r == 192 && g == 192 && b == 192) { continue; }
    target.colour_pixels[to] = 0xff000000U | uint32_t{r} | (uint32_t{g}<<8) | (uint32_t{b}<<16); target.colour_coverage[to] = 1;
  } }
}
void painter::frame(rectangle const r,std::string const &title) {
  fill(r,face); edge(r); edge({r.x+1,r.y+1,r.width-2,r.height-2});
  fill({r.x+3,r.y+3,r.width-6,17},navy); text(r.x+7,r.y+7,title,white,r.width-32);
  button({r.x+r.width-19,r.y+5,14,13},"x");
}
dialog::dialog(dialog_definition source) : definition{std::move(source)} {
  int const width{(definition.bounds.width*6+3)/4+8},height{(definition.bounds.height*13+7)/8+26};
  area = {(640-width)/2,(480-height)/2,width,height};
  for(auto const &c : definition.controls) { controls.push_back({c,c.text,{}}); }
  for(size_t i{0}; i < controls.size(); ++i) { if(interactive(controls[i])) { focus_control(static_cast<int>(i)); break; } }
}
dialog::dialog(resources const &assets,int const resource) : dialog{assets.dialogs.at(resource)} {
  id = resource;
  if(auto const found{assets.lists.find(std::to_string(id))}; found != assets.lists.end()) {
    for(auto const &[key,values] : found->second) { get(key).items = values; }
  }
}
auto dialog::get(int const control_id)->control & {
  auto const found{std::ranges::find(controls,control_id,[](auto const &c) { return c.definition.id; })};
  if(found == controls.end()) { throw format_error{"missing dialog control " + std::to_string(control_id)}; } return *found;
}
auto dialog::get(int const control_id) const->control const & {
  auto const found{std::ranges::find(controls,control_id,[](auto const &c) { return c.definition.id; })};
  if(found == controls.end()) { throw format_error{"missing dialog control " + std::to_string(control_id)}; } return *found;
}
auto dialog::rect(control const &c) const->rectangle {
  auto const b{c.definition.bounds}; int const height{c.definition.type == "#133" ? 13 : b.height};
  return {area.x+4+(b.x*6+2)/4,area.y+22+(b.y*13+4)/8,(b.width*6+2)/4,(height*13+4)/8};
}
void dialog::move(int const x,int const y) { area.x = std::clamp(x,0,std::max(0,640-area.width)); area.y = std::clamp(y,0,std::max(0,480-area.height)); }
void dialog::focus_control(int const index) {
  focus = index; auto const &c{controls.at(static_cast<size_t>(focus))}; caret = static_cast<int>(c.value.size()); anchor = 0;
}
void dialog::set_focus(int const control_id) {
  for(size_t i{0}; i < controls.size(); ++i) { if(controls[i].definition.id == control_id) { focus_control(static_cast<int>(i)); return; } }
}
auto dialog::activate(int const index)->dialog_event {
  auto &c{controls.at(static_cast<size_t>(index))};
  if(!interactive(c)) { return {}; }
  int const type{static_cast<int>(c.definition.style&15)};
  if(c.definition.type == "#128" && (type == 2 || type == 3 || type == 4 || type == 9)) {
    c.checked = type == 4 || type == 9 ? true : !c.checked; c.modified = true; return {0,c.definition.id};
  }
  return {c.definition.id,0};
}
auto dialog::update(input const &e)->dialog_event {
  if(!e.down) { dragging.reset(); }
  if(dragging && e.down) { move(e.x-(*dragging)[0],e.y-(*dragging)[1]); return {}; }
  if(dropdown >= 0) {
    auto &c{controls[static_cast<size_t>(dropdown)]}; auto r{rect(c)};
    int const rows{std::min(10,static_cast<int>(c.items.size()))}; r.y += r.height; r.height = rows*14+4;
    if(r.y+r.height > 478) { r.y = rect(c).y-r.height; }
    if(e.wheel) { c.scroll = std::clamp(c.scroll-static_cast<int>(e.wheel)*3,0,std::max(0,static_cast<int>(c.items.size())-rows)); }
    if(e.pressed(GLFW_KEY_ESCAPE)) { dropdown = -1; return {}; }
    if(e.pressed(GLFW_KEY_UP) || e.pressed(GLFW_KEY_DOWN)) {
      c.selection = std::clamp(c.selection+int{e.pressed(GLFW_KEY_DOWN)}-int{e.pressed(GLFW_KEY_UP)},0,std::max(0,static_cast<int>(c.items.size())-1));
      c.scroll = std::clamp(c.selection-rows+1,0,c.selection); return {};
    }
    if(e.clicked || e.pressed(GLFW_KEY_ENTER)) {
      dropdown = -1;
      if(e.pressed(GLFW_KEY_ENTER) || r.contains(e.x,e.y)) {
        if(e.clicked) { c.selection = std::clamp(c.scroll+(e.y-r.y-2)/14,0,static_cast<int>(c.items.size())-1); }
        c.modified = true; return {0,c.definition.id};
      }
    }
    return {};
  }
  if(e.pressed(GLFW_KEY_ESCAPE)) { return {2,0}; }
  if(e.clicked && rectangle{area.x+area.width-19,area.y+5,14,13}.contains(e.x,e.y)) { return {2,0}; }
  if(e.clicked && rectangle{area.x,area.y,area.width,20}.contains(e.x,e.y)) { dragging = {{e.x-area.x,e.y-area.y}}; return {}; }
  if(e.alt) {
    for(size_t i{0}; i < controls.size(); ++i) {
      auto const &c{controls[i]}; int const key{mnemonic(c.definition.text)};
      if(key && e.pressed(key)) {
        int index{static_cast<int>(i)};
        if(c.definition.type == "#130") { ++index; }
        if(index < static_cast<int>(controls.size()) && interactive(controls[static_cast<size_t>(index)])) {
          focus_control(index); if(controls[static_cast<size_t>(index)].definition.type == "#128") { return activate(index); }
        }
      }
    }
  }
  if(e.pressed(GLFW_KEY_TAB)) {
    for(size_t j{0}; j < controls.size(); ++j) {
      focus = (focus+(e.shift ? static_cast<int>(controls.size())-1 : 1))%static_cast<int>(controls.size());
      if(interactive(controls[static_cast<size_t>(focus)])) { focus_control(focus); break; }
    }
  }
  for(size_t i{0}; i < controls.size(); ++i) {
    auto &c{controls[i]}; auto const r{rect(c)};
    if(!c.visible || !r.contains(e.x,e.y)) { continue; }
    if(e.wheel && (c.definition.type == "#131" || (c.definition.type == "#129" && (c.definition.style&4)))) {
      c.scroll = std::max(0,c.scroll-static_cast<int>(e.wheel)*3);
      if(c.definition.type == "#131") { c.scroll = std::min(c.scroll,std::max(0,static_cast<int>(c.items.size())-(r.height-4)/12)); }
    }
    if(!e.clicked || !interactive(c)) { continue; }
    focus_control(static_cast<int>(i));
    if(c.definition.type == "#128") { return activate(focus); }
    if(c.definition.type == "#133" && !c.items.empty()) { dropdown = focus; c.scroll = std::max(0,c.selection-9); return {}; }
    if(c.definition.type == "#131" && !c.items.empty()) {
      int const rows{std::max(1,(r.height-4)/12)};
      if(e.x >= r.x+r.width-13) { c.scroll = std::clamp(c.scroll+(e.y < r.y+r.height/2 ? -rows : rows),0,std::max(0,static_cast<int>(c.items.size())-rows)); return {}; }
      c.selection = std::clamp(c.scroll+(e.y-r.y-2)/12,0,static_cast<int>(c.items.size())-1);
      bool const twice{last_control == focus && e.time-last_click < .4}; last_click = e.time; last_control = focus;
      c.modified = true; return {twice ? 1 : 0,c.definition.id};
    }
    break;
  }
  if(focus < 0) { return {}; }
  auto &c{controls[static_cast<size_t>(focus)]};
  if(!interactive(c)) { return {}; }
  if(c.definition.type == "#129" && !(c.definition.style&0x800)) {
    bool changed{false};
    if(e.ctrl && e.pressed(GLFW_KEY_A)) { anchor = 0; caret = static_cast<int>(c.value.size()); }
    if(e.pressed(GLFW_KEY_HOME)) { caret = 0; if(!e.shift) { anchor = caret; } }
    if(e.pressed(GLFW_KEY_END)) { caret = static_cast<int>(c.value.size()); if(!e.shift) { anchor = caret; } }
    if(e.pressed(GLFW_KEY_LEFT) || e.pressed(GLFW_KEY_RIGHT)) { caret = std::clamp(caret+int{e.pressed(GLFW_KEY_RIGHT)}-int{e.pressed(GLFW_KEY_LEFT)},0,static_cast<int>(c.value.size())); if(!e.shift) { anchor = caret; } }
    auto erase_selection{[&] { int const first{std::min(caret,anchor)},last{std::max(caret,anchor)}; c.value.erase(static_cast<size_t>(first),static_cast<size_t>(last-first)); caret = anchor = first; }};
    if(e.pressed(GLFW_KEY_BACKSPACE) || e.pressed(GLFW_KEY_DELETE)) {
      if(caret != anchor) { erase_selection(); }
      else if(e.pressed(GLFW_KEY_BACKSPACE) && caret) { c.value.erase(static_cast<size_t>(--caret),1); anchor = caret; }
      else if(e.pressed(GLFW_KEY_DELETE) && caret < static_cast<int>(c.value.size())) { c.value.erase(static_cast<size_t>(caret),1); }
      changed = true;
    }
    for(auto const ch : e.characters) { if(!e.ctrl && !e.alt && ch >= 32 && ch < 127 && c.value.size() < 16000) { erase_selection(); c.value.insert(static_cast<size_t>(caret++),1,static_cast<char>(ch)); anchor = caret; changed = true; } }
    if(e.pressed(GLFW_KEY_ENTER) && (c.definition.style&4)) { erase_selection(); c.value.insert(static_cast<size_t>(caret++),1,'\n'); anchor = caret; changed = true; }
    else if(e.pressed(GLFW_KEY_ENTER)) { c.modified = true; return {1,c.definition.id}; }
    if(changed) { c.modified = true; return {0,c.definition.id}; }
  } else if(c.definition.type == "#131" || c.definition.type == "#133") {
    if(e.pressed(GLFW_KEY_DOWN) || e.pressed(GLFW_KEY_UP) || e.pressed(GLFW_KEY_PAGE_DOWN) || e.pressed(GLFW_KEY_PAGE_UP)) {
      int const rows{std::max(1,(rect(c).height-4)/12)};
      c.selection = std::clamp(c.selection+int{e.pressed(GLFW_KEY_DOWN)}-int{e.pressed(GLFW_KEY_UP)}+rows*(int{e.pressed(GLFW_KEY_PAGE_DOWN)}-int{e.pressed(GLFW_KEY_PAGE_UP)}),0,std::max(0,static_cast<int>(c.items.size())-1));
      c.scroll = std::clamp(c.scroll,std::max(0,c.selection-rows+1),c.selection); c.modified = true; return {0,c.definition.id};
    }
    if(e.pressed(GLFW_KEY_SPACE) && c.definition.type == "#133" && !c.items.empty()) { dropdown = focus; return {}; }
  }
  if(e.pressed(GLFW_KEY_ENTER)) {
    if(c.definition.type == "#128") { return activate(focus); }
    return {1,0};
  }
  if(e.pressed(GLFW_KEY_SPACE) && c.definition.type == "#128") { return activate(focus); }
  return {};
}
void dialog::draw(painter &p) const {
  p.frame(area,definition.title);
  // Group boxes are behind their children even when the resource lists them last.
  for(auto const &c : controls) { if(c.visible && c.definition.type == "#128" && (c.definition.style&15) == 7) {
    auto r{rect(c)}; r.y += 4; r.height -= 4; p.edge(r,true); p.fill({r.x+6,r.y-4,painter::width(c.value)+4,10},face); p.text(r.x+8,r.y-4,c.value);
  } }
  for(size_t i{0}; i < controls.size(); ++i) {
    auto const &c{controls[i]}; if(!c.visible) { continue; } auto const r{rect(c)}; auto const colour{c.enabled ? black : shadow};
    auto const &type{c.definition.type}; int const button_type{static_cast<int>(c.definition.style&15)};
    if(type == "#128") {
      if(button_type == 7) { continue; }
      if(button_type == 2 || button_type == 3 || button_type == 4 || button_type == 9) {
        rectangle box{r.x,r.y+(r.height-11)/2,11,11}; p.fill(box,c.enabled ? white : face); p.edge(box,true);
        if(c.checked) { if(button_type == 4 || button_type == 9) { p.fill({box.x+3,box.y+3,5,5},colour); } else { p.line(box.x+2,box.y+5,box.x+4,box.y+8,colour); p.line(box.x+4,box.y+8,box.x+9,box.y+2,colour); } }
        p.text(r.x+15,r.y+(r.height-8)/2,c.value,colour,r.width-15);
      } else { p.button(r,c.value,c.enabled,false,focus == static_cast<int>(i)); }
    } else if(type == "#129" || type == "#131" || type == "#133") {
      p.fill(r,c.enabled ? white : face); p.edge(r,true);
      if(type == "#133") {
        auto const value{c.selection >= 0 && c.selection < static_cast<int>(c.items.size()) ? c.items[static_cast<size_t>(c.selection)] : c.value};
        p.text(r.x+4,r.y+6,value,colour,r.width-20); p.button({r.x+r.width-16,r.y+2,14,r.height-4},"v",c.enabled);
      } else if(type == "#131") {
        int const rows{std::max(0,(r.height-4)/12)};
        for(int j{0}; j < rows && j+c.scroll < static_cast<int>(c.items.size()); ++j) {
          int const at{j+c.scroll}; if(at == c.selection) { p.fill({r.x+2,r.y+2+j*12,r.width-16,12},navy); }
          p.text(r.x+4,r.y+4+j*12,c.items[static_cast<size_t>(at)],at == c.selection ? white : colour,r.width-20);
        }
        if(static_cast<int>(c.items.size()) > rows) { p.fill({r.x+r.width-14,r.y+2,12,r.height-4},face); p.button({r.x+r.width-14,r.y+2,12,13},"^"); p.button({r.x+r.width-14,r.y+r.height-15,12,13},"v"); }
      } else {
        bool const password{(c.definition.style&32) != 0},multi{(c.definition.style&4) != 0}; auto const value{password ? std::string(c.value.size(),'*') : c.value};
        if(multi) { p.paragraph({r.x+3,r.y+4,r.width-6,r.height-7},value,colour,c.scroll); }
        else {
          int const columns{std::max(1,(r.width-6)/6)},start{focus == static_cast<int>(i) ? std::max(0,caret-columns) : 0};
          if(focus == static_cast<int>(i) && caret != anchor) { p.fill({r.x+3,r.y+3,r.width-6,r.height-6},navy); }
          p.font.draw(p.target,r.x+3,r.y+(r.height-8)/2,value.substr(static_cast<size_t>(start),static_cast<size_t>(columns)),focus == static_cast<int>(i) && caret != anchor ? white : colour);
          if(focus == static_cast<int>(i) && c.enabled && !(c.definition.style&0x800)) { int const x{r.x+3+(caret-start)*6}; p.line(x,r.y+3,x,r.y+r.height-4,black); }
        }
      }
    } else if(type == "#130" && !c.value.starts_with('#')) {
      int x{r.x}; if((c.definition.style&3) == 2) { x = r.x+r.width-painter::width(c.value); } else if((c.definition.style&3) == 1) { x += (r.width-painter::width(c.value))/2; }
      p.paragraph({x,r.y,r.width,r.height},clean(c.value),colour);
    }
  }
  if(!notice.empty()) { p.fill({area.x+5,area.y+area.height-15,area.width-10,12},face); p.text(area.x+8,area.y+area.height-14,notice,black,area.width-16); }
  if(dropdown >= 0) {
    auto const &c{controls[static_cast<size_t>(dropdown)]}; auto r{rect(c)}; int const rows{std::min(10,static_cast<int>(c.items.size()))}; r.y += r.height; r.height = rows*14+4;
    if(r.y+r.height > 478) { r.y = rect(c).y-r.height; } p.fill(r,white); p.edge(r,true);
    for(int j{0}; j < rows && j+c.scroll < static_cast<int>(c.items.size()); ++j) { int const at{j+c.scroll}; if(at == c.selection) { p.fill({r.x+2,r.y+2+j*14,r.width-4,14},navy); } p.text(r.x+4,r.y+5+j*14,c.items[static_cast<size_t>(at)],at == c.selection ? white : black,r.width-8); }
  }
}
menu_bar::menu_bar(resources const &assets) : items{assets.menu} {}
auto menu_bar::active() const->bool { return top >= 0; }
void menu_bar::close() { top = row = subrow = -1; }
auto menu_bar::top_rect(int const index) const->rectangle {
  int x{4}; for(int i{0}; i < index; ++i) { x += painter::width(items[static_cast<size_t>(i)].title)+16; } return {x,0,painter::width(items[static_cast<size_t>(index)].title)+16,20};
}
auto menu_bar::popup_rect() const->rectangle {
  if(top < 0) { return {}; } auto const &menu{items[static_cast<size_t>(top)].children}; return {std::min(top_rect(top).x,640-menu_width(menu)),20,menu_width(menu),menu_height(menu)};
}
auto menu_bar::submenu_rect() const->rectangle {
  auto const r{popup_rect()}; if(row < 0) { return {}; }
  auto const &menu{items[static_cast<size_t>(top)].children}; auto const &children{menu[static_cast<size_t>(row)].children};
  int y{r.y+2}; for(int i{0}; i < row; ++i) { y += row_height(menu[static_cast<size_t>(i)]); }
  int const w{menu_width(children)},h{menu_height(children)}; return {r.x+r.width+w <= 640 ? r.x+r.width-2 : r.x-w+2,std::min(y,480-h),w,h};
}
auto menu_bar::update(input const &e)->int {
  for(size_t i{0}; i < items.size(); ++i) {
    if((e.alt && e.pressed(mnemonic(items[i].title))) || ((e.clicked || active()) && top_rect(static_cast<int>(i)).contains(e.x,e.y))) {
      if(e.clicked && top == static_cast<int>(i)) { close(); return 0; } top = static_cast<int>(i); row = subrow = -1; return 0;
    }
  }
  if(!active()) { return 0; }
  if(e.pressed(GLFW_KEY_ESCAPE)) { close(); return 0; }
  auto const &menu{items[static_cast<size_t>(top)].children};
  auto select{[&](menu_item const &item) { if(!enabled(item.command) || !item.command) { return 0; } int const result{item.command}; close(); return result; }};
  if(e.pressed(GLFW_KEY_LEFT) || e.pressed(GLFW_KEY_RIGHT)) { top = (top+int{e.pressed(GLFW_KEY_RIGHT)}-int{e.pressed(GLFW_KEY_LEFT)}+static_cast<int>(items.size()))%static_cast<int>(items.size()); row = subrow = -1; return 0; }
  if(e.pressed(GLFW_KEY_DOWN) || e.pressed(GLFW_KEY_UP)) {
    do { row = (row+int{e.pressed(GLFW_KEY_DOWN)}-int{e.pressed(GLFW_KEY_UP)}+static_cast<int>(menu.size()))%static_cast<int>(menu.size()); } while(menu[static_cast<size_t>(row)].title.empty());
  }
  if(row >= 0 && !menu[static_cast<size_t>(row)].children.empty()) {
    auto const &children{menu[static_cast<size_t>(row)].children}; auto const r{submenu_rect()}; int y{r.y+2};
    for(size_t i{0}; i < children.size(); ++i) {
      if(rectangle{r.x,y,r.width,row_height(children[i])}.contains(e.x,e.y)) { subrow = static_cast<int>(i); if(e.clicked) { return select(children[i]); } return 0; } y += row_height(children[i]);
    }
  }
  auto const r{popup_rect()}; int y{r.y+2};
  for(size_t i{0}; i < menu.size(); ++i) {
    if(rectangle{r.x,y,r.width,row_height(menu[i])}.contains(e.x,e.y)) { row = static_cast<int>(i); if(e.clicked && menu[i].children.empty()) { return select(menu[i]); } return 0; }
    if(e.pressed(mnemonic(menu[i].title))) { row = static_cast<int>(i); if(menu[i].children.empty()) { return select(menu[i]); } }
    y += row_height(menu[i]);
  }
  if(e.pressed(GLFW_KEY_ENTER) && row >= 0) { return select(menu[static_cast<size_t>(row)]); }
  if(e.clicked) { close(); }
  return 0;
}
void menu_bar::draw(painter &p) const {
  p.fill({0,0,640,20},face); p.line(0,19,639,19,shadow);
  for(size_t i{0}; i < items.size(); ++i) { auto const r{top_rect(static_cast<int>(i))}; if(static_cast<int>(i) == top) { p.fill(r,navy); } p.text(r.x+8,6,items[i].title,static_cast<int>(i) == top ? white : black); }
  if(!active()) { return; }
  auto draw_popup{[&](std::vector<menu_item> const &menu,rectangle r,int selected) {
    p.fill(r,face); p.edge(r); int y{r.y+2};
    for(size_t i{0}; i < menu.size(); ++i) {
      auto const &item{menu[i]}; int const h{row_height(item)};
      if(item.title.empty()) { p.line(r.x+3,y+3,r.x+r.width-4,y+3,shadow); p.line(r.x+3,y+4,r.x+r.width-4,y+4,white); }
      else {
        bool const active{static_cast<int>(i) == selected},can{!item.children.empty() || enabled(item.command)}; auto const colour{can ? active ? white : black : shadow};
        if(active) { p.fill({r.x+2,y,r.width-4,h},navy); } p.text(r.x+21,y+5,item.title,colour);
        if(auto const tab{item.title.find('\t')}; tab != std::string::npos) { auto const key{item.title.substr(tab+1)}; p.text(r.x+r.width-painter::width(key)-14,y+5,key,colour); }
        if(!item.children.empty()) { p.text(r.x+r.width-12,y+5,">",colour); }
        if(checked(item.command)) { p.text(r.x+6,y+5,"x",colour); }
      }
      y += h;
    }
  }};
  auto const &menu{items[static_cast<size_t>(top)].children}; draw_popup(menu,popup_rect(),row);
  if(row >= 0 && !menu[static_cast<size_t>(row)].children.empty()) { draw_popup(menu[static_cast<size_t>(row)].children,submenu_rect(),subrow); }
}
} // namespace flanker::gui
