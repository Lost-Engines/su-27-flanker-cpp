#include <iostream>
#include "simulation/detail/mission_rules.h"
#include "resources/game_data.h"

int main(int argc,char **argv) {
  using namespace flanker;
  try {
    if(argc != 3) { throw std::invalid_argument{"usage: flanker_mission_rules_check ASSETS FIXTURE"}; }
    data_tables image{std::filesystem::path{argv[1]} / "tables/flight.tbl"}; auto const input{read_file(argv[2])}; binary_reader r{binary_view{input}};
    auto const magic{r.take(4)}; if(std::string{magic.begin(),magic.end()} != "MRL1") { throw format_error{"not an MRL1 fixture"}; }
    size_t count{0};
    while(r.remaining()) {
      simulation::detail::world_state e{image}; e.blocks.clear();
      for(auto n{r.read<uint32_t>()}; n; --n) { auto const p{r.read<uint32_t>()}; auto const raw{r.take(r.read<uint32_t>())}; e.blocks.emplace(p,bytes{raw.begin(),raw.end()}); }
      simulation::detail::initialise_mission_rules(e);
      for(auto n{r.read<uint32_t>()}; n; --n) {
        auto const p{r.read<uint32_t>()}; auto const expected{r.take(r.read<uint32_t>())}; auto const actual{e.read_bytes(p,expected.size())};
        if(!std::ranges::equal(actual,expected)) { std::cerr << "mission rules case " << count << " at " << std::hex << p << std::dec << '\n'; return 1; }
      }
      ++count;
    }
    std::cout << count << " original mission clock and rules initialisations matched\n";
  } catch(std::exception const &error) { std::cerr << error.what() << '\n'; return 1; }
}
