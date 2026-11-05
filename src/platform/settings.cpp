#include "settings.h"
#include "platform/user_files.h"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace flanker {
namespace {
struct device { int index; std::string guid,name; };
std::vector<device> devices() {
  std::vector<device> result;
  for(int i{GLFW_JOYSTICK_1}; i <= GLFW_JOYSTICK_LAST; ++i) {
    if(!glfwJoystickPresent(i)) { continue; }
    auto const *guid{glfwGetJoystickGUID(i)}, *name{glfwGetJoystickName(i)};
    if(guid && name) { result.push_back({i,guid,name}); }
  }
  return result;
}
int selected_device(game_settings const &s) {
  if(s.device_guid.empty()) { return -1; }
  auto const list{devices()};
  for(auto const &d : list) { if(d.index == s.device_index && d.guid == s.device_guid && d.name == s.device_name) { return d.index; } }
  for(auto const &d : list) { if(d.guid == s.device_guid && d.name == s.device_name) { return d.index; } }
  return -1;
}
void validate(game_settings const &s) {
  if(s.sound < 0 || s.sound > 2 || s.detail < 0 || s.detail > 3 || s.dead_zone < 0 || s.dead_zone > 20 || s.device_index < -1 || s.device_index > GLFW_JOYSTICK_LAST || s.device_guid.size() > 256 || s.device_name.size() > 1024) { throw format_error{"invalid saved settings"}; }
  for(int axis : s.axes) { if(axis < -1 || axis >= 64) { throw format_error{"invalid joystick axis"}; } }
  for(auto centre : s.centres) { if(std::abs(int{centre}) > 12000) { throw format_error{"joystick centre outside calibration range"}; } }
}
void fill(framebuffer &f,int x,int y,int width,int height,uint8_t c) {
  for(int row{y}; row < y + height; ++row) { std::fill_n(f.pixels.begin() + row * f.width + x,width,c); }
}
constexpr std::array<uint16_t,5> actions{0,1,16,2,32};
std::string button_name(uint16_t mask) {
  switch(mask) { case 0: return "Unused"; case 1: return "Fire"; case 16: return "Select / lock"; case 2: return "Cycle weapon"; case 32: return "Centre scanner"; default: return "Custom"; }
}
}
flight::joystick_profile game_settings::profile() const {
  flight::joystick_profile p; p.rudder = axes[2] >= 0; p.throttle = axes[3] >= 0;
  int const dead{dead_zone * 16384 / 100};
  for(size_t i{0}; i < 3; ++i) {
    p.calibration[i] = {centres[i],static_cast<int16_t>(dead),static_cast<int16_t>(std::max(1,16384 + centres[i] - dead)),static_cast<int16_t>(std::max(1,16384 - centres[i] - dead))};
  }
  return p;
}
game_settings load_settings() {
  game_settings s;
  auto const path{user_config_directory() / "settings"}; std::ifstream in{path}; if(!in) { return s; }
  try {
    std::string magic,key; int version; if(!(in >> magic >> version) || magic != "FLANKER_OPTIONS" || version != 1) { throw format_error{"unsupported settings file"}; }
    while(in >> key) {
      if(key == "joystick") { in >> s.joystick; }
      else if(key == "mirrors") { in >> s.mirrors; }
      else if(key == "smooth") { in >> s.smooth; }
      else if(key == "sound") { in >> s.sound; }
      else if(key == "detail") { in >> s.detail; }
      else if(key == "device") { in >> s.device_index >> std::quoted(s.device_guid) >> std::quoted(s.device_name); }
      else if(key == "axes") { for(auto &x : s.axes) { in >> x; } }
      else if(key == "invert") { for(size_t j{0}; j < s.invert.size(); ++j) { bool v{false}; in >> v; s.invert[j] = v; } }
      else if(key == "centres") { for(auto &x : s.centres) { in >> x; } }
      else if(key == "dead_zone") { in >> s.dead_zone; }
      else if(key == "buttons") { for(auto &x : s.buttons) { in >> x; } }
      else { throw format_error{"unknown saved setting: " + key}; }
      if(!in) { throw format_error{"truncated or invalid settings"}; }
    }
    validate(s); return s;
  } catch(std::exception const &e) { std::cerr << "Settings ignored: " << e.what() << '\n'; return {}; }
}
void save_settings(game_settings const &s) {
  validate(s); auto const directory{user_config_directory()}; std::filesystem::create_directories(directory);
  std::ostringstream out;
  out << "FLANKER_OPTIONS 1\njoystick " << s.joystick << "\nmirrors " << s.mirrors << "\nsmooth " << s.smooth << "\nsound " << s.sound << "\ndetail " << s.detail << "\ndevice " << s.device_index << ' ' << std::quoted(s.device_guid) << ' ' << std::quoted(s.device_name) << "\naxes";
  for(auto x : s.axes) { out << ' ' << x; } out << "\ninvert";
  for(auto x : s.invert) { out << ' ' << x; } out << "\ncentres";
  for(auto x : s.centres) { out << ' ' << x; } out << "\ndead_zone " << s.dead_zone << "\nbuttons";
  for(auto x : s.buttons) { out << ' ' << x; } out << '\n';
  auto const stamp{std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch()).count()};
  auto const path{directory / "settings"}, temporary{directory / ("settings-" + std::to_string(stamp) + ".tmp")};
  std::ofstream file{temporary,std::ios::out | std::ios::noreplace};
  if(!file) { throw format_error{"could not create temporary options file"}; }
  try {
    file << out.str(); file.close(); if(!file) { throw format_error{"could not save options"}; }
    std::filesystem::rename(temporary,path);
  } catch(...) { file.close(); std::error_code ignored; std::filesystem::remove(temporary,ignored); throw; }
}
std::optional<flight::joystick_sample> sample_joystick(game_settings const &s) {
  if(!s.joystick) { return {}; } int const device{selected_device(s)}; if(device < 0) { return {}; }
  int count{0}; auto const *axes{glfwGetJoystickAxes(device,&count)};
  if(!axes || s.axes[0] < 0 || s.axes[1] < 0 || s.axes[0] >= count || s.axes[1] >= count) { return {}; }
  flight::joystick_sample result;
  for(size_t j{0}; j < s.axes.size(); ++j) {
    auto const index{s.axes[j]}; if(index < 0) { continue; } if(index >= count || !std::isfinite(axes[index])) { return {}; }
    double const value{std::clamp(static_cast<double>(axes[index]),-1.0,1.0) * (s.invert[j] ? -16384 : 16384)};
    result.axes[j] = static_cast<int16_t>(std::lround(value));
  }
  auto const *buttons{glfwGetJoystickButtons(device,&count)};
  for(int j{0}; buttons && j < std::min(count,4); ++j) { if(buttons[j] == GLFW_PRESS) { result.buttons |= s.buttons[static_cast<size_t>(j)]; } }
  return result;
}
settings_menu::settings_menu(game_data const &data,game_settings const &current) : value{current},small{data.cockpit_resources.at("font8x8.fnt")},large{data.cockpit_resources.at("font8x16.fnt")} {}
bool calibrate_joystick(game_settings &settings) {
  auto copy{settings}; copy.joystick = true; auto const sample{sample_joystick(copy)};
  if(!sample) { return false; }
  for(size_t j{0}; j < 3; ++j) { if(std::abs(int{sample->axes[j]}) > 12000) { return false; } }
  for(size_t j{0}; j < 3; ++j) { settings.centres[j] = sample->axes[j]; } return true;
}
void settings_menu::calibrate() {
  notice = calibrate_joystick(value) ? "Centres calibrated. Enter applies these settings." : "Select a connected device, then centre the stick and rudder.";
}
void settings_menu::change(int direction) {
  notice.clear();
  if(selection == 0) { value.joystick = !value.joystick; }
  else if(selection == 1) {
    auto const list{devices()}; int current{-1}; for(size_t j{0}; j < list.size(); ++j) { if(list[j].index == selected_device(value)) { current = static_cast<int>(j); } }
    int const next{(current + 1 + direction + static_cast<int>(list.size()) + 1) % (static_cast<int>(list.size()) + 1) - 1};
    if(next < 0) { value.device_index = -1; value.device_guid.clear(); value.device_name.clear(); }
    else { auto const &d{list[static_cast<size_t>(next)]}; value.device_index = d.index; value.device_guid = d.guid; value.device_name = d.name; }
    value.centres.fill(0);
  } else if(selection >= 2 && selection <= 5) {
    int count{0}; int const device{selected_device(value)}; if(device >= 0) { glfwGetJoystickAxes(device,&count); }
    count = std::clamp(count,2,64); auto &axis{value.axes[static_cast<size_t>(selection-2)]}; axis = (axis + 1 + direction + count + 1) % (count + 1) - 1; value.centres.fill(0);
  } else if(selection >= 6 && selection <= 9) {
    size_t const j{static_cast<size_t>(selection-6)}; value.invert[j] = !value.invert[j]; if(j < 3) { value.centres[j] = 0; }
  } else if(selection == 10) { value.dead_zone = (value.dead_zone + direction + 21) % 21; }
  else if(selection >= 11 && selection <= 14) {
    auto &button{value.buttons[static_cast<size_t>(selection-11)]}; auto const it{std::ranges::find(actions,button)}; int const index{it == actions.end() ? 0 : static_cast<int>(it-actions.begin())}; button = actions[static_cast<size_t>((index + direction + 5) % 5)];
  } else if(selection == 15) { value.sound = (value.sound + direction + 3) % 3; }
  else if(selection == 16) { value.mirrors = !value.mirrors; }
  else if(selection == 17) { value.detail = (value.detail + direction + 4) % 4; }
  else if(selection == 18) { value.smooth = !value.smooth; }
}
settings_menu::action settings_menu::update(window const &input) {
  if(input.pressed(GLFW_KEY_ESCAPE)) { return action::cancel; }
  if(input.pressed(GLFW_KEY_ENTER)) { return action::apply; }
  if(input.pressed(GLFW_KEY_C)) { calibrate(); }
  if(input.pressed(GLFW_KEY_DOWN)) { selection = (selection + 1) % 19; }
  if(input.pressed(GLFW_KEY_UP)) { selection = (selection + 18) % 19; }
  if(input.pressed(GLFW_KEY_LEFT)) { change(-1); } if(input.pressed(GLFW_KEY_RIGHT) || input.pressed(GLFW_KEY_SPACE)) { change(1); }
  if(input.clicked) { if(auto const point = input.pointer()) {
    if((*point)[1] >= 432) { return (*point)[0] >= 320 ? action::apply : action::cancel; }
    if((*point)[1] >= 64 && (*point)[1] < 64+19*18) { selection = ((*point)[1]-64)/18; change((*point)[0] < 320 ? -1 : 1); }
  } }
  return action::none;
}
void settings_menu::draw(framebuffer &target) const {
  target.clear(24); large.draw(target,16,14,"FLIGHT OPTIONS",15);
  small.draw(target,16,40,"UP/DOWN: SELECT   LEFT/RIGHT: CHANGE   C: CALIBRATE CENTRES",7);
  std::array<std::string,19> rows;
  rows[0] = std::string{"Controls: "} + (value.joystick ? "Joystick" : "Keyboard");
  rows[1] = "Device: " + (value.device_name.empty() ? "None selected" : value.device_name);
  std::array<std::string,4> const names{"Roll","Pitch","Rudder","Throttle"};
  for(size_t j{0}; j < 4; ++j) { rows[2+j] = names[j]+" axis: "+(value.axes[j]<0 ? "Keyboard" : std::to_string(value.axes[j]+1)); rows[6+j] = "Invert "+names[j]+": "+(value.invert[j] ? "Yes" : "No"); rows[11+j] = "Button "+std::to_string(j+1)+": "+button_name(value.buttons[j]); }
  rows[10] = "Dead zone: "+std::to_string(value.dead_zone)+"%";
  rows[15] = "Sound: "+std::array<std::string,3>{"All","Effects only","Off"}[static_cast<size_t>(value.sound)];
  rows[16] = std::string{"Rear-view mirrors: "}+(value.mirrors ? "On" : "Off");
  rows[17] = "Ground detail (next flight): "+std::array<std::string,4>{"None","Moderate","Most","All"}[static_cast<size_t>(value.detail)];
  rows[18] = std::string{"Renderer (next flight): "}+(value.smooth ? "Smooth (OpenGL)" : "Flat (software)");
  for(size_t j{0}; j < rows.size(); ++j) { int const y{64+static_cast<int>(j)*18}; if(static_cast<int>(j)==selection) { fill(target,8,y-2,624,18,33); } small.draw(target,16,y,rows[j].substr(0,76),static_cast<int>(j)==selection ? 15 : 7); }
  std::string status{notice};
  if(status.empty()) { auto copy{value}; copy.joystick = true; if(auto const sample = sample_joystick(copy)) { status = "Input R/P/Y/T:"; for(auto v : sample->axes) { status += " "+std::to_string(v); } } else { status = "No usable joystick selected. Keyboard flight remains available."; } }
  small.draw(target,16,416,status.substr(0,76),7); fill(target,0,432,640,48,33); large.draw(target,16,446,"ESC: CANCEL",15); large.draw(target,336,446,"ENTER: APPLY",15);
}
} // namespace flanker
