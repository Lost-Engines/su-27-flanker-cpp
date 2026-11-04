#include <iostream>
#include "render/flight_view.h"
#include "flight/airports.h"

namespace flanker {
struct flight_view_probe { static auto const &state(flight_view const &view) { return view.cameras; } };
}
int main(int argc,char **argv) {
  using namespace flanker;
  try {
    if(argc != 3) { throw std::invalid_argument{"usage: flanker_view_flow_check INSTALL MISSION"}; }
    game_data data{argv[1]}; auto source{decode_mission(read_file(argv[2]))}; source.header[14] &= ~2U;
    bool found{false};
    for(auto &a : source.aircraft) { if(a.skills[0] == 4) { a.flags &= ~64U; a.start_tick = 64; found = true; } }
    if(!found) { throw format_error{"test mission needs a player flight"}; }
    auto other{source.aircraft.front()}; other.start_tick = 0; other.skills = {1,1,1,1}; other.wing_size_index = 0; other.flags &= ~64U;
    for(auto &w : other.route) { w.position[0] += 20000; } source.aircraft.push_back(other);
    simulation::mission_runtime run{data,source}; flight_view view{data,argv[1]}; framebuffer frame;
    auto const check{[](bool value,char const *message) { if(!value) { throw format_error{message}; } }};
    auto const events{[&] { for(auto const &event : run.take_events()) { view.event(event); } }};
    auto const key{[&](uint32_t code) { run.key(code); run.key(code | 128U); events(); }};
    check(!run.player_present(),"delayed player spawned immediately"); key(0x57);
    check(run.fast_forward() && view.selected() == flight_camera::launch_clock,"F11 did not enable the launch clock"); view.draw(frame,run);
    while(!run.player_present() && run.ticks() < 80) { run.step(); events(); }
    check(run.player_present() && !run.fast_forward() && view.selected() == flight_camera::cockpit,"player launch did not leave fast-forward and return to cockpit");
    view.draw(frame,run); key(0x44); check(view.selected() == flight_camera::tactical_map,"F10 did not select map"); view.draw(frame,run);
    run.key(0x1d); key(0x44); run.key(0x9d); check(run.fast_forward(),"Ctrl+F10 did not accelerate");
    run.key(0x1d); key(0x44); run.key(0x9d); check(!run.fast_forward(),"Ctrl+F10 did not cancel acceleration");
    uint32_t selected{0};
    for(auto a{run.world().get<uint32_t>(0x482450)}; a; a = run.world().get<uint32_t>(a + 8)) {
      if(a != 0x481d50 && (run.world().get<uint32_t>(a + 0x87) & 0x1010) == 0x1010) { selected = a; break; }
    }
    check(selected != 0,"test mission has no other aircraft");
    auto &e{run.presentation_state()}; e.put<uint8_t>(0x4cfe4b,e.get<uint8_t>(0x4cfe4b) | 4); e.put<int16_t>(0x4cfe5c,e.get<int16_t>(selected + 16));
    key(0x3c); view.draw(frame,run); check(flight_view_probe::state(view).get<uint32_t>(0x484dc8) == selected,"outside view ignored map selection");
    key(0x43); view.draw(frame,run); check(flight_view_probe::state(view).get<uint32_t>(0x482344) != 0,"F9 failed to frame a nearby aircraft");
    flight::airports fields{data.image}; size_t towers{0};
    for(auto const &field : fields.entries) { if(auto const eye = run.tower_position(field.centre)) { check((*eye)[1] > 0,"tower eye is below ground"); ++towers; } }
    check(towers != 0,"no nearby airport towers were found"); key(0x3d); view.draw(frame,run);
    key(0x57); view.draw(frame,run); key(0x3b); view.draw(frame,run); check(!run.fast_forward(),"leaving F11 retained fast-forward");
    std::cout << "Delayed launch, F11, Ctrl+F10, map-to-aircraft selection, F9 and " << towers << " airport tower queries passed\n";
  } catch(std::exception const &error) { std::cerr << error.what() << '\n'; return 1; }
}
