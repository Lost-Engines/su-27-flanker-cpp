#include <cstdlib>
#include <iostream>
#include "resources/validation.h"

int main(int const argc, char const *const *const argv) {
  try {
    if(argc != 2) {
      throw std::invalid_argument{"usage: flanker_data_check ASSETS"};
    }
    flanker::game_data const data{argv[1]};
    std::cout << flanker::validate_resources(data, argv[1]) << '\n';
  } catch(std::exception const &error) {
    std::cerr << error.what() << '\n';
    return EXIT_FAILURE;
  }
}
