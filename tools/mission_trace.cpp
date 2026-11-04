#include <fstream>
#include <iostream>
#include "simulation/detail/mission_runtime_state.h"

namespace flanker::simulation {
struct mission_probe { static auto &state(mission_runtime &run) { return *run.state; } };
}

namespace {
void word(std::ostream &out,uint32_t v) { for(int j{0}; j < 4; ++j) { out.put(static_cast<char>(v >> (j * 8))); } }
void block(std::ostream &out,uint32_t p,std::span<uint8_t const> data) { word(out,p); word(out,static_cast<uint32_t>(data.size())); out.write(reinterpret_cast<char const *>(data.data()),static_cast<std::streamsize>(data.size())); }
}
int main(int argc,char **argv) {
  try {
    if(argc < 5 || argc > 6) { std::cerr << "Usage: flanker_mission_trace INSTALL MISSION TICKS OUTPUT [--replay]\n"; return 2; }
    bool const replay{argc == 6 && std::string{argv[5]} == "--replay"};
    auto const scenario{flanker::decode_mission(flanker::read_file(argv[2]))};
    flanker::game_data data{argv[1],replay && scenario.format == "FM10"}; flanker::simulation::mission_runtime run{data,scenario,replay};
    int const ticks{std::stoi(argv[3])}; std::ofstream out{argv[4],std::ios::binary}; out.write(replay ? "MRT3" : "MRT2",4);
    if(replay) { word(out,static_cast<uint32_t>(scenario.recording.size())); out.write(reinterpret_cast<char const *>(scenario.recording.data()),static_cast<std::streamsize>(scenario.recording.size())); }
    auto const &e{run.world()}; word(out,static_cast<uint32_t>(e.blocks.size())); for(auto const &[p,b] : e.blocks) { block(out,p,b); }
    auto &s{flanker::simulation::mission_probe::state(run)};
    word(out,s.guard); word(out,static_cast<uint32_t>(s.scenery.cells.size()));
    for(auto const &[key,p] : s.scenery.cells) { word(out,key[0]); word(out,key[1]); word(out,p); }
    std::vector<std::array<uint32_t,2>> allocations; auto allocate{s.e.allocate};
    s.e.allocate = [&](size_t size) { auto const p{allocate(size)}; allocations.push_back({p,static_cast<uint32_t>(size)}); return p; };
    for(int i{0}; i < ticks; ++i) {
      allocations.clear();
      for(int j{0}; j < 8; ++j) { run.step(); } run.take_events();
      std::map<uint32_t,flanker::bytes> selected;
      for(auto const &[p,n] : std::array<std::array<uint32_t,2>,9>{{{0x462a30,24},{0x462b70,4},{0x463818,0x508},{0x4645dc,36},{0x4654e8,2},{0x465760,12},{0x464450,4},{0x481b58,0x58c},{0x482450,0x408}}}) {
        flanker::bytes b(n); for(uint32_t j{0}; j < n; ++j) { b[j] = e.get<uint8_t>(p + j); } selected.emplace(p,std::move(b));
      }
      for(auto const &[p,b] : e.blocks) { if(p >= 0x20000000) { selected.emplace(p,b); } }
      word(out,static_cast<uint32_t>(allocations.size())); for(auto const &a : allocations) { word(out,a[0]); word(out,a[1]); }
      word(out,static_cast<uint32_t>(selected.size())); for(auto const &[p,b] : selected) { block(out,p,b); }
    }
    if(!out) { throw flanker::format_error{"cannot write mission trace"}; } return 0;
  } catch(std::exception const &error) { std::cerr << error.what() << '\n'; return 1; }
}
