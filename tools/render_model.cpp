#include <algorithm>
#include <array>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include "render/models.h"
#include "render/raster.h"

int main(int const argc, char const *const *const argv) {
  if(argc < 4 || argc > 6) {
    std::cerr << "usage: flanker_render_model ASSETS MODEL OUTPUT.ppm [--shadow] [--all]\n";
    return 2;
  }
  try {
    flanker::game_data const data{argv[1]};
    bool shadows{false};
    bool all{false};
    for(int i{4}; i < argc; ++i) {
      shadows |= std::string{argv[i]} == "--shadow";
      all |= std::string{argv[i]} == "--all";
    }
    for(auto const &[name, model] : data.models) {
      if(!all && name != argv[2]) {
        continue;
      }
      auto const radius{model.nodes.at(0).radius};
      flanker::model_transform transform;
      std::array<int32_t, 3> const angles{1500, 2100, 1500};
      for(size_t axis{0}; axis < 3; ++axis) {
        flanker::rotate(transform.basis, axis, angles[axis], data.trigonometry);
      }
      transform.position = {0, 0, std::max(100, radius * 2)};
      flanker::view_context view;
      if(shadows) {
        view.shadows = true;
        view.shadow_basis = {{{16384, 0, 0}, {-6000, 0, -4000}, {0, 0, 16384}}};
        view.shadow_position = {0, -std::max(100, radius / 4), 0};
      }
      flanker::model_renderer renderer{data, view};
      renderer.light_distance = radius / 2;
      renderer.flags = shadows;
      renderer.globals[0] = 1;
      std::array<int16_t, 256> parameters{};
      auto const &defaults{model.nodes.at(0).parameters};
      std::copy_n(defaults.begin(), std::min(defaults.size(), parameters.size()), parameters.begin());
      parameters[0] = 64;
      parameters[1] = 32;
      parameters[2] = 48;
      parameters[3] = 1;
      renderer.draw(name, transform, parameters, 0, true);
      flanker::framebuffer frame;
      frame.clear(8);
      frame.draw(renderer.commands);
      std::filesystem::path path{argv[3]};
      if(all) {
        path = path.parent_path() / (name + ".ppm");
      }
      frame.save_ppm(path, data.palette);
      path.replace_extension("raw");
      frame.save_indices(path);
      std::cout << name << ": " << renderer.commands.size() << " drawing commands\n";
    }
  } catch(std::exception const &error) {
    std::cerr << error.what() << '\n';
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
