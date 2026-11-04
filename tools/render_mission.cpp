#include <iostream>
#include "render/flight_view.h"

int main(int argc,char **argv) {
  using namespace flanker;
  try {
    if(argc < 5 || argc > 7) { throw std::invalid_argument{"usage: flanker_render_mission INSTALLATION MISSION TICKS OUTPUT.ppm [CAMERA [COMBAT_MODE]]"}; }
    game_data const data{argv[1]}; auto const mission{decode_mission(read_file(argv[2]))}; simulation::mission_runtime runtime{data,mission}; flight_view view{data,argv[1]};
    int const ticks{std::stoi(argv[3])}, camera{argc > 5 ? std::stoi(argv[5]) : 0}, mode{argc > 6 ? std::stoi(argv[6]) : 0};
    if(ticks < 1 || ticks > 100000 || camera < 0 || camera > 3 || mode < 0 || mode > 5) { throw std::invalid_argument{"invalid capture tick, camera or combat mode"}; }
    view.select(static_cast<flight_camera>(camera));
    if(mode) { runtime.presentation_state().put(0x481d2c,mode); runtime.command(64); }
    framebuffer target; size_t actors{0}, effects{0}, placements{0};
    for(int tick{0}; tick < ticks; ++tick) {
      try {
        for(int i{0}; i < 8; ++i) { runtime.step(); }
        if(tick % 4 == 0 || tick == ticks - 1) {
          auto const scene{runtime.scene()}; actors = std::max(actors,scene.actors.size()); effects = std::max(effects,scene.late.size()); placements = std::max(placements,scene.placements.size());
          view.draw(target,runtime);
        }
        runtime.take_events();
      } catch(std::exception const &error) { throw format_error{"tick " + std::to_string(tick) + ": " + error.what()}; }
    }
    target.save_ppm(argv[4],view.palette());
    auto const p{runtime.telemetry()};
    std::cout << "tick " << runtime.ticks() << ", speed " << p.speed << ", altitude " << p.altitude_metres << " m; scene maxima " << actors << " actors, " << effects << " effects, " << placements << " changed cells\n";
  } catch(std::exception const &e) { std::cerr << e.what() << '\n'; return 1; }
}
