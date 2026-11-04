#include <algorithm>
#include <array>
#include <filesystem>
#include <iostream>
#include <string>
#include "render/world.h"
#include "render/lighting.h"

int main(int const argc, char const *const *const argv) {
  if(argc < 8 || argc > 16) {
    std::cerr << "usage: flanker_render_world INSTALLATION X Y Z PITCH ROLL OUTPUT.ppm [--sky] [--ground] [--environment CASE] [--sun]\n";
    return 2;
  }
  try {
    flanker::game_data const data{argv[1]};
    flanker::vector3i const position{std::stoi(argv[2]), std::stoi(argv[3]), std::stoi(argv[4])};
    flanker::basis3s basis{{{0, 0, 16384}, {0, -16384, 0}, {16384, 0, 0}}};
    flanker::rotate(basis, 0, std::stoi(argv[5]), data.trigonometry);
    flanker::rotate(basis, 2, std::stoi(argv[6]), data.trigonometry);
    flanker::view_context view;
    bool sky{false}; int environment{-1}; bool sun{false};
    for(int i{8}; i < argc; ++i) {
      sky |= std::string{argv[i]} == "--sky" || std::string{argv[i]} == "--ground";
      if(std::string{argv[i]} == "--ground") { view.flags |= 0x200; }
      if(std::string{argv[i]} == "--environment" && i + 1 < argc) { environment = std::stoi(argv[++i]); sky = true; }
      if(std::string{argv[i]} == "--sun") { sun = true; }
    }
    flanker::world_renderer renderer{data};
    flanker::vector3s light{4000, 14000, -6000}; auto palette{data.palette};
    if(environment >= 0) {
      flanker::time_lighting clock{data}; flanker::lighting_state lighting;
      auto const raw{data.image.read(0x47e380, 708)}; std::copy(raw.begin(), raw.end(), lighting.palette.begin());
      std::array<int32_t, 6> const times{13 * 3600, 5 * 3600, 21 * 3600 + 15 * 60, 0, 9 * 3600, 23 * 3600};
      clock.update(lighting, times.at(static_cast<size_t>(environment)) * 16);
      view.flags = static_cast<uint16_t>(0x3200 | lighting.view_flags); view.ambient = lighting.ambient; view.diffuse = lighting.diffuse;
      light = lighting.direction; palette = flanker::display_palette(lighting.palette);
      renderer.parameters.fill(0); renderer.parameters[0] = lighting.night_colour; renderer.parameters[5] = lighting.first_glow; renderer.parameters[6] = lighting.second_glow;
      renderer.clouds.create(1, 64000, static_cast<uint32_t>(271548 + environment));
      renderer.sun_enabled = sun; renderer.sun_strength = lighting.sun_strength;
    }
    auto const camera{flanker::camera_transform(view, position, basis, light)};
    flanker::framebuffer frame;
    frame.clear(8);
    renderer.draw(view, camera, frame, sky);
    std::filesystem::path output{argv[7]};
    frame.save_ppm(output, palette); output.replace_extension("raw"); frame.save_indices(output);
    std::cout << renderer.queued_count << " queue records, " << renderer.command_count << " drawing commands\n";
  } catch(std::exception const &error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
  return 0;
}
