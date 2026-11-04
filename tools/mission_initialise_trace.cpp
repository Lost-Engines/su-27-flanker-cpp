#include <fstream>
#include <iostream>
#include "simulation/detail/mission_runtime_state.h"

namespace {
void word(std::ostream &out,uint32_t v) { for(int j{0}; j < 4; ++j) { out.put(static_cast<char>(v >> (j * 8))); } }
void blob(std::ostream &out,std::span<uint8_t const> data) {
  word(out,static_cast<uint32_t>(data.size())); out.write(reinterpret_cast<char const *>(data.data()),static_cast<std::streamsize>(data.size()));
}
void blocks(std::ostream &out,std::map<uint32_t,flanker::bytes> const &values) {
  word(out,static_cast<uint32_t>(values.size())); for(auto const &[p,b] : values) { word(out,p); blob(out,b); }
}
}
namespace flanker::simulation {
struct mission_probe {
  static void capture(game_data const &data,mission const &scenario,std::ostream &out) {
    flight::controls input;
    mission_runtime::implementation state{data,scenario,input,false,3};
    auto const &encoded{state.scenario};
    out.write("MIN1",4); blob(out,encode_mission(encoded)); blocks(out,state.e.blocks);
    std::vector<std::array<uint32_t,2>> allocations; auto allocate{state.e.allocate};
    state.e.allocate = [&](size_t size) { auto const p{allocate(size)}; allocations.push_back({p,static_cast<uint32_t>(size)}); return p; };
    state.populate();
    word(out,static_cast<uint32_t>(allocations.size())); for(auto const &a : allocations) { word(out,a[0]); word(out,a[1]); }
    std::map<uint32_t,bytes> selected;
    for(auto const &[p,n] : std::array<std::array<uint32_t,2>,15>{{
      {0x462428,4},{0x462a30,24},{0x462b70,4},{0x462b88,16},{0x463818,0x508},
      {0x4643f8,32},{0x464440,16},{0x4645dc,36},{0x4654e8,2},{0x465760,12},
      {0x465770,108},{0x468fd0,32},{0x481b58,0x58c},{0x482360,39},{0x482450,0x408}}}) {
      selected.emplace(p,state.e.read_bytes(p,n));
    }
    for(auto const &[p,b] : state.e.blocks) { if(p >= 0x20000000) { selected.emplace(p,b); } }
    blocks(out,selected);
  }
};
}
int main(int argc,char **argv) {
  using namespace flanker;
  try {
    if(argc != 4) { throw std::invalid_argument{"usage: flanker_mission_initialise_trace INSTALL MISSION OUTPUT"}; }
    game_data data{argv[1]}; auto const scenario{decode_mission(read_file(argv[2]))};
    std::ofstream out{argv[3],std::ios::binary}; simulation::mission_probe::capture(data,scenario,out);
    if(!out) { throw format_error{"cannot write initialisation trace"}; }
  } catch(std::exception const &error) { std::cerr << error.what() << '\n'; return 1; }
}
