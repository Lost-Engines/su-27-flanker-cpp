#include <array>
#include <filesystem>
#include <iostream>
#include <string>
#include "render/world.h"

int main(int const argc, char const *const *const argv) {
  if(argc < 8 || argc > 10) {
    std::cerr << "usage: flanker_render_world INSTALLATION X Y Z PITCH ROLL OUTPUT.ppm [--sky] [--ground]\n";
    return 2;
  }
  try {
    flanker::game_data const data{argv[1]};
    flanker::vector3i const position{std::stoi(argv[2]), std::stoi(argv[3]), std::stoi(argv[4])};
    flanker::basis3s basis{{{0, 0, 16384}, {0, -16384, 0}, {16384, 0, 0}}};
    flanker::rotate(basis, 0, std::stoi(argv[5]), data.trigonometry);
    flanker::rotate(basis, 2, std::stoi(argv[6]), data.trigonometry);
    flanker::view_context view;
    bool sky{false};
    for(int i{8}; i < argc; ++i) {
      sky |= std::string{argv[i]} == "--sky" || std::string{argv[i]} == "--ground";
      if(std::string{argv[i]} == "--ground") { view.flags |= 0x200; }
    }
    auto const camera{flanker::camera_transform(view, position, basis, {4000, 14000, -6000})};
    flanker::world_renderer renderer{data};
    flanker::framebuffer frame;
    frame.clear(8);
    renderer.draw(view, camera, frame, sky);
    std::filesystem::path output{argv[7]};
    frame.save_ppm(output, data.palette); output.replace_extension("raw"); frame.save_indices(output);
    std::cout << renderer.queued_count << " queue records, " << renderer.command_count << " drawing commands\n";
  } catch(std::exception const &error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
  return 0;
}
