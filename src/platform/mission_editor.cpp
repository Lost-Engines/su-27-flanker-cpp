#include "mission_editor.h"
#include "editor/aircraft_rules.h"
#include "editor/mission_rules.h"
#include "editor/defaults.h"
#include "flight/terrain_queries.h"
#include "simulation/mission_preparation.h"
#include "platform/user_files.h"
#include "render/detail/map_palette.h"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <format>

namespace flanker {
namespace {
constexpr std::array<std::string_view,4> pages{"Aircraft","Objects","Mission","Weather"};
std::vector<std::string> const sides{"Unknown","Russia","Ukraine","USA","Turkey"};
std::vector<std::string> const skills{"Average","Good","High","Excellent","Me"};
std::vector<std::string> const sorties{"Nothing","Escort","CAP","Intercept","GAI","CAS","Fighter sweep","Ground attack","Antiradar","Pinpoint strike","Antiship strike","AWACS","Runway attack","Observation"};
std::vector<std::string> const commands{"Turning point","Take-off","Landing","Bombing","Missile to ground","Missile to ship","Rocket attack","Begin loop","End loop","Wingmen on","Wingmen off","Lock altitude","Unlock altitude"};
template<typename T,typename B> void put(B &bytes,size_t at,T value) {
  auto const bits{static_cast<std::make_unsigned_t<T>>(value)};
  for(size_t j{0}; j < sizeof(T); ++j) { bytes.at(at+j) = static_cast<uint8_t>(bits >> (j*8)); }
}
void fill(framebuffer &frame,int x,int y,int width,int height,uint8_t colour) {
  for(int row{std::max(0,y)}; row < std::min(frame.height,y+height); ++row) {
    std::fill(frame.pixels.begin()+row*frame.width+std::max(0,x),frame.pixels.begin()+row*frame.width+std::min(frame.width,x+width),colour);
  }
}
}
mission_editor::mission_editor(game_data const &data,std::filesystem::path const &directory,mission source,bool const fresh)
  : data{data},catalogue{directory},font{data.cockpit_archive.at("font8x8.fnt")},terrain{data},scenario{simulation::prepare_live_mission(source,data.trigonometry)} {
  flight::airports const airfields{data.image};
  for(size_t j{0}; j < 6; ++j) { airports[j] = airfields.entries[j].centre; }
  if(fresh) {
    scenario = {}; scenario.format = "FM15"; scenario.title = "New mission"; scenario.header = editor::default_header();
    eye = {airports[0][0],1200000,airports[0][2]};
    scenario.records.push_back(editor::default_weather(data.trigonometry)); add_aircraft(); history.clear(); dirty = false;
  }
  if(!scenario.aircraft.empty()) {
    auto const i{std::ranges::find_if(scenario.aircraft,[](auto const &a) { return a.skills[0] == 4; })};
    if(i != scenario.aircraft.end()) { aircraft = static_cast<size_t>(i-scenario.aircraft.begin()); }
    if(!scenario.aircraft[aircraft].route.empty()) { auto const p{scenario.aircraft[aircraft].route.front().position}; eye[0] = p[0]; eye[2] = p[2]; eye[1] = 1200000; }
  }
  form();
}
std::array<rgb,256> mission_editor::palette() const { return detail::map_palette(data); }
bool mission_editor::allowed(uint32_t const mask) const { return (editor::permissions(scenario.header[11]) & mask) != 0; }
bool mission_editor::route_editable() const {
  if(scenario.aircraft.empty()) { return false; }
  auto const &a{scenario.aircraft[aircraft]};
  return allowed(0x200) || (a.side == scenario.header[10] && allowed(0x100));
}
void mission_editor::checkpoint() {
  history.push_back(scenario); if(history.size() > 32) { history.erase(history.begin()); } dirty = true; notice.clear();
}
void mission_editor::validate() {
  for(auto &a : scenario.aircraft) { editor::validate_route(a,catalogue.aircraft.at(a.type).limits,airports); }
  // The native surface writer derives its shape word from the unit catalogue.
  // Type 255 carries an explicit shape instead and must retain that word.
  for(auto &r : scenario.records) { if(r.kind == 2 && r.payload[3] < 30) {
    auto const shape{binary_view{data.image.read(0x468b90+uint32_t{r.payload[3]}*36,2)}.read<uint16_t>(0)};
    put(r.payload,19,shape);
  } }
  scenario = simulation::prepare_live_mission(scenario,data.trigonometry);
  form(); // Preparation replaces record storage; refresh callbacks into it.
}
void mission_editor::add_aircraft() {
  aircraft_definition a; a.side = scenario.header[10]; a.skills = {2,2,2,2}; a.sortie = 0;
  if(std::ranges::none_of(scenario.aircraft,[](auto const &v) { return v.skills[0] == 4; })) { a.skills[0] = 4; }
  a.fuel = catalogue.aircraft[0].fuel_capacity; a.start_tick = binary_view{scenario.header}.read<uint32_t>(2);
  auto p{eye}; p[1] = 64000; a.route = {{p,444,0,0},{{p[0]+160000,p[1],p[2]},444,0,0}};
  auto const &presets{catalogue.aircraft[0].presets}; if(!presets.empty()) { a.payloads = presets.front().payloads; }
  // Keep a record slot for each flight so removing one cannot reorder other objects.
  while(std::ranges::count(scenario.records,uint16_t{1},&mission_record::kind) < static_cast<ptrdiff_t>(scenario.aircraft.size())) { scenario.records.push_back({1,{}}); }
  scenario.records.push_back({1,{}}); scenario.aircraft.push_back(std::move(a)); aircraft = scenario.aircraft.size()-1; waypoint_index = 0;
}
void mission_editor::erase_aircraft() {
  size_t flight{0};
  for(auto i{scenario.records.begin()}; i != scenario.records.end(); ++i) { if(i->kind == 1 && flight++ == aircraft) { scenario.records.erase(i); break; } }
  scenario.aircraft.erase(scenario.aircraft.begin()+static_cast<ptrdiff_t>(aircraft)); aircraft = 0; waypoint_index = 0;
}
std::vector<size_t> mission_editor::objects() const {
  std::vector<size_t> result; for(size_t j{0}; j < scenario.records.size(); ++j) { auto const k{scenario.records[j].kind}; if(k == 2 || k == 8 || k == 12) { result.push_back(j); } } return result;
}
void mission_editor::add_object(uint16_t const kind) {
  mission_record r{kind,bytes(kind == 2 ? 21 : kind == 8 ? 10 : 13)};
  if(kind == 2) { r.payload[2] = scenario.header[10]; r.payload[3] = 0; r.payload[18] = 2; put(r.payload,4,eye[0]); put(r.payload,8,flight::terrain_queries{data.terrain}.height(eye)); put(r.payload,12,eye[2]); }
  if(kind == 8) { put(r.payload,0,uint16_t{1}); put(r.payload,2,uint32_t{960}); }
  if(kind == 12) { r.payload[0] = 0; put(r.payload,1,eye[0]); put(r.payload,9,eye[2]); }
  scenario.records.push_back(std::move(r)); object = objects().size()-1;
}
void mission_editor::save() {
  validate(); auto const path{save_user_file("missions","mission",".mis",encode_mission(scenario))}; dirty = false; notice = "Saved " + path.filename().string();
}
void mission_editor::button(std::string label,std::function<void()> action,bool const enabled) {
  fields.push_back({std::move(label),"Enter",[action](int) { action(); },{},enabled});
}
void mission_editor::number(std::string label,int64_t value,int64_t minimum,int64_t maximum,int64_t step,std::function<void(int64_t)> set,bool enabled) {
  auto apply{[=](int64_t v) { if(v < minimum || v > maximum) { throw format_error{"value must be " + std::to_string(minimum) + " to " + std::to_string(maximum)}; } set(v); }};
  fields.push_back({std::move(label),std::to_string(value),[=](int direction) { apply(std::clamp(value+direction*step,minimum,maximum)); },[=](std::string const &text) {
    int64_t v{}; auto const result{std::from_chars(text.data(),text.data()+text.size(),v)};
    if(result.ec != std::errc{} || result.ptr != text.data()+text.size()) { throw format_error{"enter a whole number"}; } apply(v);
  },enabled});
}
void mission_editor::choices(std::string label,int value,std::vector<std::string> labels,std::function<void(int)> set,bool enabled) {
  auto display{value >= 0 && static_cast<size_t>(value) < labels.size() ? labels[static_cast<size_t>(value)] : std::to_string(value)};
  fields.push_back({std::move(label),std::move(display),[value,labels=std::move(labels),set](int direction) { auto const n{static_cast<int>(labels.size())}; if(n) { set((value+direction+n)%n); } },{},enabled});
}
void mission_editor::text(std::string label,std::string value,size_t limit,std::function<void(std::string const &)> set,bool enabled) {
  fields.push_back({std::move(label),value,{},[=](std::string const &v) { if(v.size() > limit) { throw format_error{"text is too long"}; } set(v); },enabled});
}
void mission_editor::form() {
  fields.clear(); auto const full{scenario.header[11] == 0};
  if(page == 0) {
    if(!scenario.aircraft.empty()) {
      aircraft = std::min(aircraft,scenario.aircraft.size()-1); auto &a{scenario.aircraft[aircraft]};
      number("Flight",static_cast<int64_t>(aircraft+1),1,static_cast<int64_t>(scenario.aircraft.size()),1,[this](int64_t v) { aircraft = static_cast<size_t>(v-1); waypoint_index = 0; }); fields.back().changes_mission = false;
      bool const own{a.side == scenario.header[10]}, all{allowed(0x200)}, editable{route_editable()};
      choices("Side",a.side,sides,[&a](int v) { a.side = static_cast<uint8_t>(v); },all);
      std::vector<std::string> types; for(auto const &t : catalogue.aircraft) { types.push_back(t.name); }
      choices("Aircraft",a.type,types,[this,&a](int v) { a.type = static_cast<uint8_t>(v); a.fuel = catalogue.aircraft[a.type].fuel_capacity; a.sortie = 0; a.payloads.clear(); if(a.type > 0 && a.type < 14 && a.skills[0] == 4) { a.skills[0] = 2; } editor::validate_route(a,catalogue.aircraft[a.type].limits,airports); },all || (own && allowed(0x2000)));
      number("Wing size",a.wing_size_index+1,1,4,1,[&a](int64_t v) { a.wing_size_index = static_cast<uint8_t>(v-1); },all || (own && allowed(0x400)));
      choices("Sortie",a.sortie,sorties,[this,&a](int v) { for(int j{0}; j < 14; ++j) { auto const next{(v+j)%14}; if(catalogue.aircraft[a.type].sorties & (1<<next)) { a.sortie = static_cast<uint8_t>(next); return; } } },all || (own && allowed(0x800)));
      for(size_t j{0}; j < 4; ++j) {
        auto labels{skills}; if(j || (a.type > 0 && a.type < 14)) { labels.pop_back(); }
        choices(j ? "Wingman " + std::to_string(j) : "Leader",a.skills[j],labels,[this,&a,j](int v) { if(v == 4) { for(auto &other : scenario.aircraft) { if(other.skills[0] == 4) { other.skills[0] = 2; } } } a.skills[j] = static_cast<uint8_t>(v); },all || (own && allowed(0x400)));
      }
      number("Start time (seconds)",a.start_tick/16,0,99*86400,60,[&a](int64_t v) { a.start_tick = static_cast<uint32_t>(v*16); },all || (own && allowed(0x1000)));
      choices("Random factor",(a.flags & 64) != 0,{"Off","On"},[&a](int v) { a.flags = static_cast<uint16_t>((a.flags & ~64U) | (v ? 64 : 0)); },all || (own && allowed(0x4000)));
      number("Fuel (percent)",int64_t{a.fuel}*100/catalogue.aircraft[a.type].fuel_capacity,20,100,10,[this,&a](int64_t v) { a.fuel = static_cast<uint32_t>(catalogue.aircraft[a.type].fuel_capacity * ((v/10)*10) / 100); },all || (own && allowed(0x10000)));
      std::vector<std::string> presets{"Custom"}; std::vector<size_t> indices;
      int preset{0}; for(size_t j{0}; j < catalogue.aircraft[a.type].presets.size(); ++j) { auto const &p{catalogue.aircraft[a.type].presets[j]}; if(p.sorties & (1 << a.sortie)) { presets.push_back(p.name); indices.push_back(j); if(a.payloads == p.payloads) { preset = static_cast<int>(indices.size()); } } }
      choices("Payload",preset,presets,[this,&a,indices](int v) { if(v) { a.payloads = catalogue.aircraft[a.type].presets[indices.at(static_cast<size_t>(v-1))].payloads; } },all || (own && allowed(0x8000)));
      if(!a.route.empty()) {
        waypoint_index = std::min(waypoint_index,a.route.size()-1); auto &w{a.route[waypoint_index]};
        number("Waypoint",static_cast<int64_t>(waypoint_index+1),1,static_cast<int64_t>(a.route.size()),1,[this](int64_t v) { waypoint_index = static_cast<size_t>(v-1); }); fields.back().changes_mission = false;
        auto validate_point{[this,&a] { editor::validate_route(a,catalogue.aircraft[a.type].limits,airports); }};
        choices("Action",w.command,commands,[&w,validate_point](int v) { w.command = static_cast<uint16_t>(v); validate_point(); },editable);
        number("Altitude (m)",w.position[1]/32,0,24000,100,[&w,validate_point](int64_t v) { w.position[1] = static_cast<int32_t>(v*32); validate_point(); },editable);
        number("Speed (km/h)",int64_t{w.speed}*18/10,0,5000,50,[&w,validate_point](int64_t v) { w.speed = static_cast<int16_t>(v*10/18); validate_point(); },editable);
        number("Command argument",w.argument,0,65535,1,[&w](int64_t v) { w.argument = static_cast<uint16_t>(v); },editable);
        number("Initial waypoint",a.initial_waypoint,1,std::max<int64_t>(1,static_cast<int64_t>(a.route.size())-1),1,[&a](int64_t v) { a.initial_waypoint = static_cast<uint16_t>(v); },editable);
        button("Delete waypoint",[this,&a] { a.route.erase(a.route.begin()+static_cast<ptrdiff_t>(waypoint_index)); waypoint_index = 0; editor::validate_route(a,catalogue.aircraft[a.type].limits,airports); },editable && a.route.size() > 1);
      }
      button("Delete flight",[this] { erase_aircraft(); },editable);
    }
    button("Add flight",[this] { add_aircraft(); },allowed(0x20));
  } else if(page == 1) {
    auto list{objects()};
    if(!list.empty()) {
      object = std::min(object,list.size()-1); auto &r{scenario.records[list[object]]};
      number("Object",static_cast<int64_t>(object+1),1,static_cast<int64_t>(list.size()),1,[this](int64_t v) { object = static_cast<size_t>(v-1); }); fields.back().changes_mission = false;
      binary_view const raw{r.payload}; bool editable{full};
      if(r.kind == 2) {
        editable = !(raw.read<uint16_t>(0) & 0x10) && (full || (scenario.header[11] == 4 && r.payload[2] == scenario.header[10]));
        std::vector<std::string> types;
        for(uint32_t j{0}; j < 30; ++j) { auto const b{data.image.read(0x468b90+j*36,18)}; auto name{binary_view{b}.string(2,16)}; if(auto end=name.find('\0');end!=std::string::npos) { name.resize(end); } types.push_back(name); }
        choices("Type",r.payload[3],types,[&r](int v) { r.payload[3] = static_cast<uint8_t>(v); },editable);
        choices("Side",r.payload[2],sides,[&r](int v) { r.payload[2] = static_cast<uint8_t>(v); },full);
        choices("Skill",r.payload[18],{skills.begin(),skills.begin()+4},[&r](int v) { r.payload[18] = static_cast<uint8_t>(v); },editable);
        number("Heading (degrees)",raw.read<uint16_t>(16)*360/16384,0,359,15,[&r](int64_t v) { put(r.payload,16,static_cast<uint16_t>(v*16384/360)); },editable);
      } else if(r.kind == 8) {
        editable = allowed(0x10);
        constexpr std::array<std::string_view,15> failures{"Radar","","EOS","MLWS","Hydraulics","Autopilot","Left engine","Right engine","Pitot","","Helmet sight","ACS","ECM","HUD","MFD"};
        for(size_t j{0}; j < failures.size(); ++j) { if(!failures[j].empty()) {
          choices(std::string{failures[j]},(raw.read<uint16_t>(0) >> j) & 1,{"Working","Failed"},[&r,j](int v) { auto const mask{binary_view{r.payload}.read<uint16_t>(0)}; put(r.payload,0,static_cast<uint16_t>((mask & ~(1U<<j)) | (static_cast<unsigned>(v)<<j))); },editable);
        } }
        number("Delay (seconds)",raw.read<uint32_t>(2)/16,0,99*86400,60,[&r](int64_t v) { put(r.payload,2,static_cast<uint32_t>(v*16)); },allowed(0x10));
        number("Random delay (seconds)",raw.read<uint32_t>(6)/16,0,99*86400,60,[&r](int64_t v) { put(r.payload,6,static_cast<uint32_t>(v*16)); },allowed(0x10));
      } else if(r.kind == 12) { choices("Scenery target",r.payload[0],{"Hostile","Friendly"},[&r](int v) { r.payload[0] = static_cast<uint8_t>(v); },full); }
      button("Delete object",[this,list] { scenario.records.erase(scenario.records.begin()+static_cast<ptrdiff_t>(list[object])); object = 0; },editable);
    }
    button("Add ground unit",[this] { add_object(2); },allowed(0x40));
    button("Add system failure",[this] { add_object(8); },allowed(0x10));
    button("Add scenery target",[this] { add_object(12); },full);
  } else if(page == 2) {
    text("Title",scenario.title,120,[this](auto const &v) { scenario.title = v; },full);
    text("Briefing",scenario.briefing,12000,[this](auto const &v) { scenario.briefing = v; },full);
    choices("Player side",scenario.header[10],sides,[this](int v) { scenario.header[10] = static_cast<uint8_t>(v); },full);
    number("Start time (seconds)",binary_view{scenario.header}.read<uint32_t>(2)/16,0,99*86400,3600,[this](int64_t v) { put(scenario.header,2,static_cast<uint32_t>(v*16)); },full);
    for(size_t j{0}; j < 4; ++j) {
      std::array<std::string,4> const labels{"Allow hard landings","Disable external views","Permit recovery","Show all map objects"};
      choices(labels[j],(scenario.header[14] >> j) & 1,{"Off","On"},[this,j](int v) { scenario.header[14] = static_cast<uint8_t>((scenario.header[14] & ~(1U<<j)) | (static_cast<unsigned>(v)<<j)); },j == 0 || scenario.header[11] <= 1);
    }
    choices("Survivability",scenario.header[38],{"Realistic","Normal","Good","High"},[this](int v) { scenario.header[38] = static_cast<uint8_t>(v); });
    choices("Minimum skill",scenario.header[12],{skills.begin(),skills.begin()+4},[this](int v) { scenario.header[12] = static_cast<uint8_t>(v); scenario.header[13] = std::max(scenario.header[12],scenario.header[13]); });
    choices("Maximum skill",scenario.header[13],{skills.begin(),skills.begin()+4},[this](int v) { scenario.header[13] = static_cast<uint8_t>(v); scenario.header[12] = std::min(scenario.header[12],scenario.header[13]); });
    fields.push_back({"Classification",std::array<std::string,5>{"Unclassified","Training","Pilot","Squadron leader","General"}.at(std::min<size_t>(4,scenario.header[11])),{},{},false});
    if(!full) { text("Declassify (password)","",7,[this](auto const &v) { if(!editor::declassify(scenario,v)) { throw format_error{"incorrect mission password"}; } }); }
    else {
      choices("Classify as",pending_classification-1,{"Training","Pilot","Squadron leader","General"},[this](int v) { pending_classification = v+1; }); fields.back().changes_mission = false;
      text("Mission password",classification_password,7,[this](auto const &v) { classification_password = v; }); fields.back().changes_mission = false;
      button("Apply classification",[this] { editor::classify(scenario,static_cast<uint8_t>(pending_classification),classification_password); classification_password.clear(); });
    }
  } else {
    auto i{std::ranges::find(scenario.records,uint16_t{10},&mission_record::kind)};
    if(i == scenario.records.end()) { button("Add weather settings",[this] { scenario.records.push_back(editor::default_weather(data.trigonometry)); },allowed(4)); }
    else {
      auto &r{*i}; binary_view const raw{r.payload};
      auto word{[this,&r,&raw](std::string label,size_t at,int low,int high,int step) { number(label,raw.read<int16_t>(at),low,high,step,[&r,at](int64_t v) { put(r.payload,at,static_cast<int16_t>(v)); },allowed(4)); }};
      word("Temperature (C)",28,-15,35,1); word("Pressure (mb)",30,867,1067,1);
      choices("Clouds",raw.read<int16_t>(48),{"Clear","Light"},[&r](int v) { put(r.payload,48,static_cast<int16_t>(v)); },allowed(4));
      number("Cloud base (m)",raw.read<int32_t>(40)/32,2000,4000,100,[&r](int64_t v) { put(r.payload,40,static_cast<int32_t>(v*32)); },allowed(4));
      number("50m wind (km/h)",raw.read<int16_t>(36)*18/10,0,54,9,[&r](int64_t v) { put(r.payload,36,static_cast<int16_t>(v*10/18)); },allowed(4));
      word("50m direction (degrees)",38,0,359,15);
      number("1000m wind (km/h)",raw.read<int16_t>(32)*18/10,0,99,9,[&r](int64_t v) { put(r.payload,32,static_cast<int16_t>(v*10/18)); },allowed(4));
      word("1000m direction (degrees)",34,0,359,15);
      for(size_t j{0}; j < 3; ++j) {
        auto const at{8+j*2}; std::array<std::string,3> const names{"Mountain turbulence (m/s)","2000m turbulence (m/s)","8000m turbulence (m/s)"};
        std::vector<std::string> strengths; for(int n{0}; n <= std::array<int,3>{30,20,15}[j]; ++n) { strengths.push_back(std::to_string(n/2)+(n%2 ? ".5" : ".0")); }
        choices(names[j],raw.read<int16_t>(at),strengths,[&r,at](int v) { put(r.payload,at,static_cast<int16_t>(v)); },allowed(4));
      }
      button("Weather defaults",[this,&r] { r = editor::default_weather(data.trigonometry); },allowed(4));
    }
  }
  if(!fields.empty()) { selected = std::min(selected,fields.size()-1); }
  if(selected < scroll) { scroll = selected; } if(selected >= scroll+12) { scroll = selected-11; }
}
point2s mission_editor::project(vector3i p) const {
  auto const x{200 + int64_t{p[2]-eye[2]}*201/eye[1]};
  auto const y{192 - int64_t{p[0]-eye[0]}*193*16384/(int64_t{eye[1]}*15731)};
  return {narrow16(std::clamp<int64_t>(x,-32000,32000)),narrow16(std::clamp<int64_t>(y,-32000,32000))};
}
vector3i mission_editor::unproject(int x,int y) const {
  return {narrow32(int64_t{eye[0]}-(int64_t{y}-192)*eye[1]*15731/(193*16384)),0,narrow32(int64_t{eye[2]}+(int64_t{x}-200)*eye[1]/201)};
}
mission_editor::action mission_editor::update(window const &input) {
  try {
    bool const ctrl{input.held(GLFW_KEY_LEFT_CONTROL) || input.held(GLFW_KEY_RIGHT_CONTROL)};
    bool const shift{input.held(GLFW_KEY_LEFT_SHIFT) || input.held(GLFW_KEY_RIGHT_SHIFT)};
    if(confirming) {
      if(input.pressed(GLFW_KEY_D)) { return action::back; }
      if(input.pressed(GLFW_KEY_S)) { save(); return action::back; }
      if(input.pressed(GLFW_KEY_ESCAPE)) { confirming = false; } return action::none;
    }
    if(typing) {
      if(input.pressed(GLFW_KEY_ESCAPE)) { typing = false; return action::none; }
      if(ctrl && input.pressed(GLFW_KEY_A)) { entry.clear(); }
      if(input.pressed(GLFW_KEY_BACKSPACE) && !entry.empty()) { entry.pop_back(); }
      for(auto const c : input.characters) { if(c >= 32 && c < 127 && entry.size() < 12000) { entry += static_cast<char>(c); } }
      if(input.pressed(GLFW_KEY_ENTER)) {
        if(shift && entry_label == "Briefing") { entry += '\n'; }
        else { auto before{scenario}; try { accept_entry(entry); } catch(...) { scenario = std::move(before); throw; } if(entry_changes) { history.push_back(std::move(before)); if(history.size() > 32) { history.erase(history.begin()); } dirty = true; } typing = false; form(); }
      }
      return action::none;
    }
    if(input.pressed(GLFW_KEY_ESCAPE)) { if(dirty) { confirming = true; } else { return action::back; } }
    if(ctrl && input.pressed(GLFW_KEY_S)) { save(); }
    if(ctrl && input.pressed(GLFW_KEY_Z) && !history.empty()) { scenario = std::move(history.back()); history.pop_back(); dirty = true; form(); }
    if(ctrl && input.pressed(GLFW_KEY_F)) {
      validate(); auto const player{std::ranges::find_if(scenario.aircraft,[](auto const &a) { return a.skills[0] == 4; })};
      if(player == scenario.aircraft.end() || player->route.empty()) { throw format_error{"choose a player aircraft with a route before flying"}; } save(); return action::fly;
    }
    for(int j{0}; j < 4; ++j) { if(input.pressed(GLFW_KEY_F1+j)) { page = j; selected = scroll = 0; form(); } }
    if(input.pressed(GLFW_KEY_TAB) && !fields.empty()) { selected = (selected+(shift ? fields.size()-1 : 1))%fields.size(); form(); }
    auto invoke{[&](bool type,int direction) {
      if(fields.empty() || !fields[selected].enabled) { notice = "This mission restricts that change"; return; }
      auto f{fields[selected]};
      if(type && f.edit) { typing = true; entry_changes = f.changes_mission; entry = f.value; entry_label = f.label; accept_entry = f.edit; return; }
      if(f.adjust) { if(f.changes_mission) { checkpoint(); } try { f.adjust(direction); } catch(...) { if(f.changes_mission) { scenario = std::move(history.back()); history.pop_back(); } throw; } form(); }
    }};
    if(input.pressed(GLFW_KEY_ENTER)) { invoke(true,1); }
    if(input.pressed(GLFW_KEY_LEFT)) { invoke(false,-1); } if(input.pressed(GLFW_KEY_RIGHT)) { invoke(false,1); }
    if(input.pressed(GLFW_KEY_UP) && selected) { --selected; form(); }
    if(input.pressed(GLFW_KEY_DOWN) && selected+1 < fields.size()) { ++selected; form(); }
    if(!ctrl) {
      int const north{input.pressed(GLFW_KEY_W)-input.pressed(GLFW_KEY_S)},east{input.pressed(GLFW_KEY_D)-input.pressed(GLFW_KEY_A)};
      if(north || east) { eye[0] = std::clamp(eye[0]+north*(eye[1]/5),-4500000,7000000); eye[2] = std::clamp(eye[2]+east*(eye[1]/5),-8500000,10000000); cached = false; }
    }
    if(auto p=input.pointer()) {
      auto const [x,y]{*p};
      if(input.clicked && y < 32) { page = std::clamp(x/160,0,3); selected = scroll = 0; form(); }
      else if(x >= 400) {
        if(input.wheel_delta != 0) { auto const at{static_cast<int>(selected)+(input.wheel_delta < 0 ? 2 : -2)}; selected = static_cast<size_t>(std::clamp(at,0,std::max(0,static_cast<int>(fields.size())-1))); form(); }
        if(input.clicked && y >= 40 && y < 424) { auto const index{scroll+static_cast<size_t>((y-40)/32)}; if(index < fields.size()) { selected = index; invoke((y-40)%32 >= 15,shift ? -1 : 1); } }
      } else if(y >= 40 && y < 424) {
        if(input.wheel_delta != 0) { eye[1] = static_cast<int32_t>(std::clamp(eye[1]*std::pow(1.25,-input.wheel_delta),32000.0,6000000.0)); cached = false; }
        if(glfwGetMouseButton(input.get(),GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS) {
          point2s const now{narrow16(x),narrow16(y-40)};
          if(pan_from) { auto const a{unproject((*pan_from)[0],(*pan_from)[1])},b{unproject(now[0],now[1])}; eye[0] = std::clamp(narrow32(int64_t{eye[0]}+a[0]-b[0]),-4500000,7000000); eye[2] = std::clamp(narrow32(int64_t{eye[2]}+a[2]-b[2]),-8500000,10000000); cached = false; }
          pan_from = now;
        } else { pan_from.reset(); }
        if(input.clicked && page == 0) {
          if((ctrl || shift) && route_editable()) {
            auto &a{scenario.aircraft[aircraft]}; auto position{unproject(x,y-40)}; checkpoint();
            if(shift && a.route.size() < 32) { position[1] = a.route.empty() ? 64000 : a.route.back().position[1]; a.route.push_back({position,444,0,0}); waypoint_index = a.route.size()-1; }
            else if(ctrl && !a.route.empty()) { position[1] = a.route[waypoint_index].position[1]; a.route[waypoint_index].position = position; }
            editor::validate_route(a,catalogue.aircraft[a.type].limits,airports); form();
          } else {
            int best{100}; for(size_t a{0}; a < scenario.aircraft.size(); ++a) { for(size_t j{0}; j < scenario.aircraft[a].route.size(); ++j) { auto const xy{project(scenario.aircraft[a].route[j].position)}; auto const distance{std::abs(x-xy[0])+std::abs(y-40-xy[1])}; if(distance < best) { best = distance; aircraft = a; waypoint_index = j; } } } form();
          }
        }
        if(input.clicked && page == 1) {
          auto const list{objects()};
          bool movable{false}; if(!list.empty()) { auto const &r{scenario.records[list[object]]}; movable = allowed(0x200) || (r.kind == 2 && scenario.header[11] == 4 && r.payload[2] == scenario.header[10] && !(binary_view{r.payload}.read<uint16_t>(0)&0x10)); }
          if(!list.empty() && ctrl && movable) { auto &r{scenario.records[list[object]]}; if(r.kind == 2 || r.kind == 12) { checkpoint(); auto const at{r.kind == 2 ? 4U : 1U}; auto point{unproject(x,y-40)}; point[1] = flight::terrain_queries{data.terrain}.height(point); put(r.payload,at,point[0]); put(r.payload,at+4,point[1]); put(r.payload,at+8,point[2]); } }
          else { int best{100}; for(size_t j{0}; j < list.size(); ++j) { auto const &r{scenario.records[list[j]]}; if(r.kind != 2 && r.kind != 12) { continue; } binary_view const b{r.payload}; auto const at{r.kind == 2 ? 4U : 1U}; auto const xy{project({b.read<int32_t>(at),0,b.read<int32_t>(at+8)})}; int const distance{std::abs(x-xy[0])+std::abs(y-40-xy[1])}; if(distance < best) { best = distance; object = j; } } form(); }
        }
      } else { pan_from.reset(); }
    }
  } catch(std::exception const &error) { typing = false; accept_entry = {}; notice = error.what(); form(); }
  return action::none;
}
void mission_editor::draw(framebuffer &target) {
  if(!cached) {
    map.clear(8); view_context view; view.flags = 0xb21b; view.scales = {15731,16384,15731}; view.centre = {201,193};
    auto const camera{camera_transform(view,eye,basis3s{{{0,0,16384},{-16384,0,0},{0,-16384,0}}},{0,12000,-10000})}; terrain.draw(view,camera,map); cached = true;
  }
  target.clear(19);
  for(int y{0}; y < 384; ++y) { std::copy_n(map.pixels.begin()+y*400,400,target.pixels.begin()+(y+40)*640); }
  auto line{[&](point2s a,point2s b,uint8_t colour) { target.line({narrow16(a[0]-320),narrow16(a[1]-200)},{narrow16(b[0]-320),narrow16(b[1]-200)},colour); }};
  auto marker{[&](point2s p,uint8_t colour,int radius) { if(p[0] < 0 || p[0] >= 400 || p[1] < 0 || p[1] >= 384) { return; } fill(target,p[0]-radius,p[1]+40-radius,radius*2+1,radius*2+1,colour); }};
  for(auto const &p : airports) { auto const xy{project(p)}; marker(xy,15,3); if(xy[0] >= 0 && xy[0] < 350 && xy[1] >= 0 && xy[1] < 374) { font.draw(target,xy[0]+5,xy[1]+40,"AIRFIELD",15); } }
  for(size_t i{0}; i < scenario.aircraft.size(); ++i) {
    auto const &a{scenario.aircraft[i]}; uint8_t const colour{static_cast<uint8_t>(i == aircraft ? 14 : a.side == scenario.header[10] ? 10 : 12)};
    for(size_t j{0}; j < a.route.size(); ++j) { auto const p{project(a.route[j].position)}; if(j) { line(project(a.route[j-1].position),p,colour); } marker(p,colour,i == aircraft && j == waypoint_index ? 3 : 1); if(i == aircraft && p[0] >= 0 && p[0] < 375 && p[1] >= 0 && p[1] < 370) { font.draw(target,p[0]+5,p[1]+40,std::to_string(j+1),colour); } }
  }
  auto const list{objects()}; for(size_t j{0}; j < list.size(); ++j) { auto const &r{scenario.records[list[j]]}; if(r.kind == 2 || r.kind == 12) { auto const at{r.kind == 2 ? 4U : 1U}; binary_view const b{r.payload}; marker(project({b.read<int32_t>(at),0,b.read<int32_t>(at+8)}),j == object && page == 1 ? 14 : 12,2); } }
  fill(target,0,0,640,40,24); fill(target,400,32,240,392,19); fill(target,0,424,640,56,24);
  for(size_t j{0}; j < pages.size(); ++j) { if(static_cast<int>(j) == page) { fill(target,static_cast<int>(j)*160,0,160,30,32); } font.draw(target,static_cast<int>(j)*160+8,10,"F"+std::to_string(j+1)+": "+std::string{pages[j]},15); }
  for(size_t row{0}; row < 12 && scroll+row < fields.size(); ++row) {
    auto const index{scroll+row}; auto const &f{fields[index]}; int const y{40+static_cast<int>(row)*32};
    if(index == selected) { fill(target,402,y,238,30,32); }
    font.draw(target,408,y+3,f.label.substr(0,28),f.enabled ? 15 : 8); auto value{f.label.find("password") != std::string::npos ? std::string(f.value.size(),'*') : f.value}; std::replace(value.begin(),value.end(),'\n',' '); font.draw(target,416,y+16,value.substr(0,27),f.enabled ? 14 : 8);
  }
  if(fields.size() > 12) { fill(target,636,40,4,384,8); fill(target,636,40+static_cast<int>(scroll*384/fields.size()),4,static_cast<int>(12*384/fields.size()),15); }
  font.draw(target,8,430,"TAB/ARROWS: FIELDS  ENTER: EDIT  CTRL+S: SAVE  CTRL+F: SAVE+FLY",15);
  font.draw(target,8,442,"MAP: WHEEL ZOOM / RIGHT DRAG PAN / CTRL+CLICK MOVE",7);
  font.draw(target,8,454,"SHIFT+CLICK: ADD WAYPOINT  CTRL+Z: UNDO  ESC: BACK",7);
  font.draw(target,8,468,(notice.empty() ? (dirty ? "Unsaved changes - " : "")+scenario.title : notice).substr(0,78),14);
  if(typing || confirming) {
    fill(target,40,80,560,320,19); fill(target,40,80,560,24,32);
    font.draw(target,48,88,confirming ? "SAVE CHANGES?" : entry_label,15);
    if(confirming) { font.draw(target,56,144,"S: SAVE AND EXIT    D: DISCARD    ESC: KEEP EDITING",15); }
    else {
      auto shown{entry_label.find("password") != std::string::npos ? std::string(entry.size(),'*') : entry}; shown += '_';
      size_t start{shown.size() > 1400 ? shown.size()-1400 : 0}; int x{56},y{116};
      for(size_t j{start}; j < shown.size() && y < 365; ++j) { if(shown[j] == '\n' || x >= 576) { x = 56; y += 10; if(shown[j] == '\n') { continue; } } font.draw(target,x,y,std::string(1,shown[j]),15); x += 8; }
      font.draw(target,56,380,"ENTER: APPLY  SHIFT+ENTER: NEW LINE  CTRL+A: CLEAR  ESC: CANCEL",14);
    }
  }
}
} // namespace flanker
