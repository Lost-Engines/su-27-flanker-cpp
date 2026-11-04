#include <iostream>
#include "simulation/mission_preparation.h"
#include "resources/game_data.h"

int main(int argc,char **argv) {
  using namespace flanker;
  try {
    if(argc != 3) { throw std::invalid_argument{"usage: flanker_mission_preparation_check INSTALL FIXTURE"}; }
    game_data data{argv[1]}; auto const raw{read_file(argv[2])}; binary_reader reader{binary_view{raw,"mission preparation fixture"}};
    auto const magic{reader.take(4)}; if(std::string{magic.begin(),magic.end()} != "MPM1") { throw format_error{"invalid fixture"}; }
    size_t count{0};
    while(reader.remaining()) {
      auto const source{reader.take(reader.read<uint32_t>())}; auto const expected{reader.take(reader.read<uint32_t>())};
      auto const actual{encode_mission(simulation::prepare_live_mission(decode_mission(source),data.trigonometry))};
      if(!std::ranges::equal(actual,expected)) { throw format_error{"editor conversion differs at case " + std::to_string(count)}; }
      ++count;
    }
    std::cout << count << " complete mission streams match the original editor conversion\n";
  } catch(std::exception const &error) { std::cerr << error.what() << '\n'; return 1; }
}
