#include "debrief_menu.h"
#include <algorithm>
#include <format>

namespace flanker {
namespace {
constexpr std::array<std::string_view,3> initiators{"PLAYER","FLIGHT","ALL"};
constexpr std::array<std::string_view,4> statuses{"ALL","HITS","DESTROYED","EXPIRED"};
std::string short_text(std::string text,size_t width) { if(text.size() > width) { text.resize(width - 1); text += '~'; } return text; }
}

debrief_menu::debrief_menu(game_data const &data,std::filesystem::path const &directory,debrief_log const &log)
  : font{data.cockpit_archive.at("font8x8.fnt")}, heading{data.cockpit_archive.at("font8x16.fnt")}, log{log} {
  executable const editor{find_file(directory,"su27.exe")};
  for(size_t j{0}; j < categories.size(); ++j) {
    // The editor indexes these fields separately in its packed 27-byte table.
    uint32_t const offset{static_cast<uint32_t>(j) * 27};
    categories[j] = editor.read(0x453a3a + offset,1)[0];
    auto const field{editor.read(0x453a46 + offset,4)};
    auto const found{data.registry.find(static_cast<uint16_t>(j))}; names[j] = found != data.registry.end() ? found->second : "OBJECT";
    if(auto const address = binary_view{field}.read<uint32_t>(0)) {
      auto const text{editor.read(address,128)}; auto const label{binary_view{text}.terminated_string(0)};
      if(!label.empty()) { names[j] = label; }
    }
  }
  refresh();
}
void debrief_menu::refresh() { results = associate_debrief(log.events,categories,log.header[10],filter); scroll = 0; }
std::string debrief_menu::name(debrief_event const &e) const {
  auto const label{e.model >= 0 && static_cast<size_t>(e.model) < names.size() ? names[static_cast<size_t>(e.model)] : "OBJECT"};
  return label;
}
bool debrief_menu::update(window const &input) {
  if(input.pressed(GLFW_KEY_ESCAPE) || input.pressed(GLFW_KEY_ENTER)) { return true; }
  if(input.pressed(GLFW_KEY_TAB)) { details = !details; scroll = 0; }
  if(input.pressed(GLFW_KEY_S)) { filter.side = (filter.side + 1) % 6; refresh(); }
  if(input.pressed(GLFW_KEY_I)) { filter.initiator = (filter.initiator + 1) % 3; refresh(); }
  if(input.pressed(GLFW_KEY_T)) { filter.status = (filter.status + 1) % 4; refresh(); }
  int delta{input.pressed(GLFW_KEY_DOWN) - input.pressed(GLFW_KEY_UP)};
  if(input.pressed(GLFW_KEY_PAGE_DOWN)) { delta += 24; } if(input.pressed(GLFW_KEY_PAGE_UP)) { delta -= 24; }
  if(input.wheel_delta != 0) { delta += input.wheel_delta > 0 ? -3 : 3; }
  size_t const count{details ? results.rows.size() : results.participants.size()}, page{details ? 24U : 15U};
  scroll = static_cast<size_t>(std::clamp(static_cast<int64_t>(scroll) + delta,int64_t{0},static_cast<int64_t>(count > page ? count - page : 0)));
  if(input.clicked) { if(auto const p = input.pointer(); p && (*p)[1] >= 440) { if((*p)[0] < 420) { details = !details; scroll = 0; } else { return true; } } }
  return false;
}
void debrief_menu::draw(framebuffer &target) const {
  target.clear(19); heading.draw(target,16,12,"MISSION DEBRIEF",15);
  font.draw(target,16,40,short_text(log.title,76),14);
  if(details) {
    font.draw(target,16,64,std::format("S: SIDE {}   I: {}   T: {}",filter.side == 5 ? "ALL" : std::to_string(filter.side),initiators[static_cast<size_t>(filter.initiator)],statuses[static_cast<size_t>(filter.status)]),14);
    font.draw(target,16,88,"TIME    INITIATOR         WEAPON        TARGET          RESULT",15);
    for(size_t j{0}; j < 24 && j + scroll < results.rows.size(); ++j) {
      auto const &row{results.rows[j + scroll]}; auto const &owner{log.events[row.owner]}; auto const &weapon{log.events[*row.weapon]};
      auto const *victim{row.target ? &log.events[*row.target] : nullptr}; uint32_t const tick{victim ? victim->tick : weapon.tick};
      auto const result{!victim ? "EXPIRED" : victim->flags & 32 ? "DESTROYED" : victim->flags & 8 ? "HIT" : "CONTACT"};
      auto const text{std::format("{:02}:{:02}   {:<17} {:<13} {:<15} {}",tick / 960,tick / 16 % 60,short_text(name(owner),17),short_text(name(weapon),13),victim ? short_text(name(*victim),15) : "-",result)};
      font.draw(target,16,108 + static_cast<int>(j) * 13,text,7);
    }
    if(results.rows.empty()) { font.draw(target,16,118,"No weapon results match these filters.",7); }
  } else {
    font.draw(target,16,68,"                   DESTROYED     LOST",15);
    std::array<std::string_view,4> const groups{"Aircraft","Radars","SAM systems","Ships"};
    for(size_t j{0}; j < groups.size(); ++j) {
      font.draw(target,16,84 + static_cast<int>(j) * 16,std::format("{:<20} {:>7}  {:>7}",groups[j],results.totals[j * 2],results.totals[j * 2 + 1]),7);
    }
    font.draw(target,16,160,"UNIT                 SIDE    GUN      MISSILES    BOMBS",15);
    font.draw(target,16,174,"                            FIRED/HIT  FIRED/HIT  FIRED/HIT",7);
    size_t j{0};
    for(auto const &[id,p] : results.participants) {
      if(j++ < scroll) { continue; } if(j > scroll + 15) { break; }
      auto const &event{log.events[p.event]};
      font.draw(target,16,192 + static_cast<int>(j - scroll - 1) * 14,std::format("{:<20} {:>2}   {:>4}/{:<4} {:>4}/{:<4} {:>4}/{:<4}",short_text(name(event) + " #" + std::to_string(static_cast<uint16_t>(id)),20),event.side,p.counts[0],p.counts[1],p.counts[4],p.counts[5],p.counts[6],p.counts[7]),7);
    }
    if(results.participants.empty()) { font.draw(target,16,192,"No units have entered this mission yet.",7); }
  }
  font.draw(target,16,426,std::format("{} recorded events   {} weapon results",log.events.size(),results.rows.size()),7);
  font.draw(target,16,448,details ? "TAB: SUMMARY   UP/DOWN: SCROLL" : "TAB: EVENT DETAILS   UP/DOWN: SCROLL",14);
  font.draw(target,448,448,"ENTER: RETURN",15);
}
} // namespace flanker
