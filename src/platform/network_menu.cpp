#include "network_menu.h"
#include <charconv>

namespace flanker {
network_menu::network_menu(game_data const &d) : small{d.cockpit_resources.at("font8x8.fnt")},large{d.cockpit_resources.at("font8x16.fnt")} {}
peer_options network_menu::value() const {
  auto const port{[](std::string const &s,bool zero) {
    unsigned value{0}; auto const r{std::from_chars(s.data(),s.data()+s.size(),value)};
    if(r.ec != std::errc{} || r.ptr != s.data()+s.size() || value>65535 || (!zero && !value)) { throw format_error{"Enter a port from 1 to 65535 (local port may be 0)."}; }
    return static_cast<uint16_t>(value);
  }};
  if(!host && fields[0].empty()) { throw format_error{"Enter the host's IPv4 address or hostname."}; }
  return {host,fields[0],port(fields[1],false),port(fields[2],true),{}};
}
network_menu::action network_menu::update(window const &input) {
  if(input.pressed(GLFW_KEY_ESCAPE)) { return action::cancel; }
  if(input.pressed(GLFW_KEY_TAB) || input.pressed(GLFW_KEY_DOWN)) { selection = (selection+1)%4; }
  if(input.pressed(GLFW_KEY_UP)) { selection = (selection+3)%4; }
  if(input.clicked) { if(auto p=input.pointer()) {
    if((*p)[1]>=432) { return (*p)[0]<320 ? action::cancel : action::connect; }
    if((*p)[1]>=88 && (*p)[1]<216) { selection = ((*p)[1]-88)/32; if(!selection) { host = !host; } }
  } }
  if(!selection && (input.pressed(GLFW_KEY_LEFT) || input.pressed(GLFW_KEY_RIGHT) || input.pressed(GLFW_KEY_SPACE))) { host = !host; }
  if(selection) {
    auto &text{fields[static_cast<size_t>(selection-1)]};
    if(input.pressed(GLFW_KEY_BACKSPACE) && !text.empty()) { text.pop_back(); }
    if(input.pressed(GLFW_KEY_DELETE)) { text.clear(); }
    for(auto c:input.characters) { if(text.size()<60 && ((selection==1 && c>=33 && c<127) || (selection>1 && c>='0' && c<='9'))) { text += static_cast<char>(c); } }
  }
  if(input.pressed(GLFW_KEY_ENTER)) { return action::connect; }
  return action::none;
}
void network_menu::draw(framebuffer &target) const {
  target.clear(24); large.draw(target,16,14,"MULTIPLAYER",15);
  small.draw(target,16,48,"UP/DOWN: SELECT   TYPE TO EDIT   DELETE: CLEAR FIELD",7);
  std::array<std::string,4> rows{std::string{"Mode: "}+(host ? "Host a mission" : "Join a host"),"Host address: "+fields[0],"Host UDP port: "+fields[1],"Local UDP port: "+fields[2]};
  for(int i{0}; i<4; ++i) { small.draw(target,16,96+i*32,(i==selection ? "> " : "  ")+rows[static_cast<size_t>(i)].substr(0,73),i==selection ? 15 : 7); }
  small.draw(target,16,264,"The selected mission supplies your local player flight.",7);
  small.draw(target,16,280,"Use distinct Me flights for each player; edit them beforehand.",7);
  small.draw(target,16,312,"Host: use the local UDP port shown above.",7);
  small.draw(target,16,328,"Joining: enter the host's address and host UDP port.",7);
  small.draw(target,16,344,"For two games on one computer, set the client's local port to 0.",7);
  if(!notice.empty()) { small.draw(target,16,392,notice.substr(0,76),14); }
  large.draw(target,16,446,"ESC: CANCEL",15); large.draw(target,336,446,"ENTER: CONNECT",15);
}
}
