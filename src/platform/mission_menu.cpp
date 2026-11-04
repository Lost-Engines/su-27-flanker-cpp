#include "mission_menu.h"
#include "platform/user_files.h"
#include "resources/recording.h"
#include <algorithm>
#include <cctype>
#include <format>
#include <iostream>

namespace flanker {
namespace {
constexpr std::array<std::string_view,9> categories{"All","Training","Pilot","Squadron leader","General","Unclassified","Recordings","Saved situations","My missions"};
constexpr size_t visible_rows{22}, text_rows{35};
std::vector<std::string> wrap(std::string_view const source,size_t const width) {
  std::vector<std::string> lines; std::string line,word;
  auto const flush_word{[&] {
    if(word.empty()) { return; }
    if(!line.empty() && line.size() + word.size() + 1 > width) { lines.push_back(line); line.clear(); }
    while(word.size() > width) { if(!line.empty()) { lines.push_back(line); line.clear(); } lines.push_back(word.substr(0,width)); word.erase(0,width); }
    if(!word.empty()) { if(!line.empty()) { line += ' '; } line += word; word.clear(); }
  }};
  for(auto const ch : source) {
    if(ch == '\r') { continue; }
    if(ch == '\n') { flush_word(); lines.push_back(line); line.clear(); }
    else if(static_cast<unsigned char>(ch) <= 32) { flush_word(); }
    else { word += ch; }
  }
  flush_word(); if(!line.empty()) { lines.push_back(line); }
  return lines;
}
void fill(framebuffer &frame,int left,int top,int right,int bottom,uint8_t colour) {
  for(int y{top}; y <= bottom; ++y) { std::fill(frame.pixels.begin() + y * frame.width + left,frame.pixels.begin() + y * frame.width + right + 1,colour); }
}
int classification(mission_choice const &entry) { if(entry.authored) { return 8; } if(entry.saved) { return 7; } auto const &m{entry.scenario}; if(!m.recording.empty()) { return 6; } return m.header[11] >= 1 && m.header[11] <= 4 ? m.header[11] : 5; }
}

mission_menu::mission_menu(game_data const &data,std::filesystem::path const &directory)
  : directory{directory}, small{data.cockpit_archive.at("font8x8.fnt")}, large{data.cockpit_archive.at("font8x16.fnt")} { reload(); }

void mission_menu::reload() {
  choices.clear();
  std::filesystem::path missions; std::vector<std::filesystem::path> extras;
  for(auto const &entry : std::filesystem::directory_iterator{directory}) {
    if(!entry.is_directory()) { continue; }
    auto const name{lower_ascii(entry.path().filename().string())};
    if(name == "mission") { missions = entry.path(); }
    else if(name == "new missions") { extras.push_back(entry.path()); }
  }
  if(missions.empty()) { throw format_error{"missing MISSION directory"}; }
  std::vector<std::filesystem::path> locations{missions}; locations.insert(locations.end(),extras.begin(),extras.end());
  auto const recordings{user_data_directory() / "recordings"};
  if(std::filesystem::is_directory(recordings)) { locations.push_back(recordings); }
  auto const saves{user_data_directory() / "saves"};
  if(std::filesystem::is_directory(saves)) { locations.push_back(saves); }
  auto const authored{user_data_directory() / "missions"};
  if(std::filesystem::is_directory(authored)) { locations.push_back(authored); }
  for(auto const &location : locations) { for(auto const &entry : std::filesystem::recursive_directory_iterator{location}) {
    if(!entry.is_regular_file() || lower_ascii(entry.path().extension().string()) != ".mis") { continue; }
    try { choices.push_back({entry.path(),decode_mission(read_file(entry.path())),location == saves,location == authored}); }
    catch(format_error const &error) { std::cerr << entry.path().filename().string() << ": " << error.what() << '\n'; }
  }
  }
  std::ranges::sort(choices,[](mission_choice const &a,mission_choice const &b) {
    int const ca{classification(a)},cb{classification(b)};
    return ca != cb ? ca < cb : lower_ascii(a.path.generic_string()) < lower_ascii(b.path.generic_string());
  });
  if(choices.empty()) { throw format_error{"no readable missions in MISSION"}; }
  filter();
}

void mission_menu::prepare() {
  text_scroll = 0; briefing.clear(); recording_note.clear(); replay_available = false;
  if(filtered.empty()) { return; }
  auto const &entry{selected()};
  if(!entry.scenario.recording.empty()) {
    try {
      input_playback playback{decode_recording(entry.scenario.recording)}; replay_available = true;
      recording_note = std::format("P: WATCH RECORDING ({:02}:{:02})",playback.end_tick() / 960,playback.end_tick() / 16 % 60);
    } catch(format_error const &) { recording_note = "RECORDING DAMAGED OR UNSUPPORTED"; }
  }
  briefing = wrap(entry.scenario.briefing,45);
  if(briefing.empty()) { briefing.emplace_back("No briefing was supplied for this mission."); }
}
void mission_menu::filter() {
  filtered.clear();
  for(size_t i{0}; i < choices.size(); ++i) { if(!category || classification(choices[i]) == category) { filtered.push_back(i); } }
  selection = scroll = 0; prepare();
}
void mission_menu::move(int const amount) {
  if(filtered.empty()) { return; }
  selection = static_cast<size_t>(std::clamp(static_cast<int>(selection) + amount,0,static_cast<int>(filtered.size() - 1)));
  if(selection < scroll) { scroll = selection; }
  if(selection >= scroll + visible_rows) { scroll = selection - visible_rows + 1; }
  prepare();
}
mission_choice const &mission_menu::selected() const { return choices.at(filtered.at(selection)); }
size_t mission_menu::size() const { return choices.size(); }

mission_menu::action mission_menu::update(window const &input) {
  if(input.pressed(GLFW_KEY_J) && !filtered.empty()) { return action::network; }
  if(input.pressed(GLFW_KEY_N)) { return action::create; }
  if(input.pressed(GLFW_KEY_E) && !filtered.empty()) { return action::edit; }
  if(input.pressed(GLFW_KEY_O)) { return action::options; }
  if(input.pressed(GLFW_KEY_M)) { mirrors = !mirrors; }
  if(input.pressed(GLFW_KEY_ESCAPE)) { return action::quit; }
  if(input.pressed(GLFW_KEY_LEFT) || input.pressed(GLFW_KEY_RIGHT)) {
    category = (category + (input.pressed(GLFW_KEY_RIGHT) ? 1 : 8)) % 9; filter();
  }
  if(input.pressed(GLFW_KEY_DOWN)) { move(1); } if(input.pressed(GLFW_KEY_UP)) { move(-1); }
  if(input.pressed(GLFW_KEY_HOME)) { move(-static_cast<int>(choices.size())); }
  if(input.pressed(GLFW_KEY_END)) { move(static_cast<int>(choices.size())); }
  auto const page{[&](int delta) { text_scroll = static_cast<size_t>(std::clamp(static_cast<int>(text_scroll) + delta,0,std::max(0,static_cast<int>(briefing.size()) - static_cast<int>(text_rows)))); }};
  if(input.pressed(GLFW_KEY_PAGE_DOWN)) { page(static_cast<int>(text_rows)); }
  if(input.pressed(GLFW_KEY_PAGE_UP)) { page(-static_cast<int>(text_rows)); }
  if(auto const p = input.pointer()) {
    auto const [x,y]{*p};
    if(input.wheel_delta != 0) { if(x < 252) { move(input.wheel_delta > 0 ? -3 : 3); } else { page(input.wheel_delta > 0 ? -3 : 3); } }
    if(input.clicked) {
      if(y>=460 && x>=156 && x<300 && recording_note.empty()) { return action::network; }
      else if(x >= 500 && y < 30) { return action::options; }
      else if(x >= 360 && y < 30) { mirrors = !mirrors; }
      else if(x < 472 && y >= 460 && replay_available) { return action::replay; }
      else if(y >= 32 && y < 55) { category = (category + (x < 320 ? 8 : 1)) % 9; filter(); }
      else if(x < 248 && y >= 64 && y < 64 + static_cast<int>(visible_rows) * 16) {
        size_t const row{scroll + static_cast<size_t>((y - 64) / 16)};
        if(row < filtered.size()) { selection = row; prepare(); }
      } else if(x >= 472 && y >= 440 && !filtered.empty()) { return action::fly; }
    }
  }
  if(input.pressed(GLFW_KEY_P) && replay_available) { return action::replay; }
  if(input.pressed(GLFW_KEY_ENTER) && !filtered.empty()) { return action::fly; }
  return action::none;
}

void mission_menu::draw(framebuffer &target) const {
  target.clear(19); fill(target,0,0,639,55,24); fill(target,251,64,252,431,35);
  large.draw(target,16,9,"SU-27 FLANKER",15);
  small.draw(target,360,13,mirrors ? "M: MIRRORS ON" : "M: MIRRORS OFF",14);
  small.draw(target,504,13,"O: OPTIONS",14);
  auto const filter_label{std::format("<  {}  >     {} missions",categories[static_cast<size_t>(category)],filtered.size())};
  small.draw(target,16,38,filter_label,14);
  for(size_t row{0}; row < visible_rows && row + scroll < filtered.size(); ++row) {
    size_t const at{row + scroll}; int const y{64 + static_cast<int>(row) * 16};
    auto const &entry{choices[filtered[at]]};
    if(at == selection) { fill(target,8,y - 2,244,y + 11,32); }
    auto label{entry.scenario.title.empty() ? entry.path.stem().string() : entry.scenario.title};
    if(label.size() > 28) { label.resize(25); label += "..."; }
    small.draw(target,12,y,label,at == selection ? 15 : 7);
  }
  if(!filtered.empty()) {
    auto const &entry{selected()}; auto const title{wrap(entry.scenario.title,45)};
    for(size_t j{0}; j < std::min<size_t>(2,title.size()); ++j) { small.draw(target,264,64 + static_cast<int>(j) * 10,title[j],15); }
    small.draw(target,264,90,std::string{categories[static_cast<size_t>(classification(entry))]},14);
    small.draw(target,264,104,entry.path.filename().string().substr(0,45),7);
    for(size_t j{0}; j < text_rows && j + text_scroll < briefing.size(); ++j) { small.draw(target,264,130 + static_cast<int>(j) * 8,briefing[j + text_scroll],7); }
    if(briefing.size() > text_rows) { small.draw(target,264,423,"PAGE UP/DOWN: MORE BRIEFING",14); }
  }
  fill(target,0,440,639,479,24); fill(target,472,440,639,479,33);
  small.draw(target,12,448,"ARROWS: SELECT   LEFT/RIGHT: CATEGORY",7);
  small.draw(target,12,464,recording_note.empty() ? "E: EDIT  N: NEW  J: MULTIPLAYER  ESC: QUIT" : recording_note,7);
  large.draw(target,488,450,"ENTER: FLY",15);
}
} // namespace flanker
