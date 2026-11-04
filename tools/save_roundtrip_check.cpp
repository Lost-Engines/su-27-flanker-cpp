#include <fstream>
#include <iostream>
#include "simulation/mission_runtime.h"

int main(int argc,char **argv) {
  using namespace flanker;
  try {
    if(argc < 4 || argc > 5) { throw std::invalid_argument{"usage: flanker_save_roundtrip_check INSTALL MISSION TICKS [OUTPUT]"}; }
    game_data data{argv[1]}; auto const scenario{decode_mission(read_file(argv[2]))}; simulation::mission_runtime live{data,scenario};
    int const ticks{std::stoi(argv[3])};
    for(int j{0}; j < ticks * 8; ++j) { live.step(); } live.take_events();
    auto const saved{live.saved_mission()}; auto const encoded{encode_mission(saved)}; auto const decoded{decode_mission(encoded)};
    if(encoded != encode_mission(decoded)) { throw format_error{"saved mission codec differs"}; }
    if(binary_view{saved.header}.read<uint32_t>(2) != live.world().get<uint32_t>(0x462b70)) { throw format_error{"saved mission lost its clock"}; }
    simulation::mission_runtime loaded{data,decoded};
    auto const initial{loaded.telemetry().mission_time};
    for(int j{0}; j < 256 * 8; ++j) { loaded.step(); } loaded.take_events();
    if(loaded.ticks() != 256 || loaded.telemetry().mission_time != initial + 256) { throw format_error{"reloaded mission clock did not advance"}; }
    if(argc == 5) { std::ofstream out{argv[4],std::ios::binary}; out.write(reinterpret_cast<char const *>(encoded.data()),static_cast<std::streamsize>(encoded.size())); if(!out) { throw format_error{"cannot write requested saved mission"}; } }
    std::cout << "Saved at tick " << ticks << ": " << saved.aircraft.size() << " flights, " << saved.records.size() << " records; reloaded 256 ticks\n";
  } catch(std::exception const &error) { std::cerr << error.what() << '\n'; return 1; }
}
