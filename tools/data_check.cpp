#include <cstdlib>
#include <iostream>
#include "render/models.h"
#include "render/raster.h"
#include "resources/validation.h"
#include "simulation/detail/presentation.h"

namespace {
auto model_frame(flanker::game_data const &data, std::string const &name, uint32_t const tick, bool const parked = false, std::span<int16_t const> parameters = {}) {
  flanker::model_renderer renderer{data, {}};
  flanker::model_transform pose;
  flanker::rotate(pose.basis, 0, 1500, data.trigonometry);
  flanker::rotate(pose.basis, 1, 2100, data.trigonometry);
  pose.position[2] = data.models.at(name).nodes.at(0).radius * 2;
  if(parked) {
    flanker::simulation::detail::animate_parameters(renderer.globals, tick);
    renderer.draw(name, pose, parameters, 0, true);
  } else {
    renderer.draw_preview(name, pose, tick);
  }
  flanker::framebuffer frame;
  frame.draw(renderer.commands);
  return frame.pixels;
}
} // anonymous namespace

int main(int const argc, char const *const *const argv) {
  try {
    if(argc != 2) {
      throw std::invalid_argument{"usage: flanker_data_check ASSETS"};
    }
    flanker::game_data const data{argv[1]};
    for(std::string const name : {"rls", "rls1", "tu95", "tu95c", "tu142"}) {
      if(model_frame(data, name, 0) == model_frame(data, name, 12)) {
        throw flanker::format_error{name + " has no visible motion"};
      }
    }
    if(model_frame(data, "tu95", 0, true) != model_frame(data, "tu95", 12, true)) {
      throw flanker::format_error{"parked Tu-95 propellers moved"};
    }
    if(model_frame(data, "rls", 0) != model_frame(data, "rls", 48)) {
      throw flanker::format_error{"rls dish did not return after three seconds"};
    }
    // GENERAL6's live Udaloy supplies 55 words. Its two extra radar fittings read 58 and 59.
    std::array<int16_t, 60> udaloy{};
    udaloy[43] = 4096;
    auto const neutral{model_frame(data, "bpk", 0, true, udaloy)};
    if(model_frame(data, "bpk", 0, true, std::span{udaloy}.first(55)) != neutral) {
      throw flanker::format_error{"short Udaloy pose changed the neutral radar fittings"};
    }
    udaloy[58] = 2048;
    udaloy[59] = 1024;
    if(model_frame(data, "bpk", 0, true, udaloy) == neutral) {
      throw flanker::format_error{"Udaloy radar fittings ignored explicit pose angles"};
    }
    std::cout << flanker::validate_resources(data, argv[1]) << '\n';
  } catch(std::exception const &error) {
    std::cerr << error.what() << '\n';
    return EXIT_FAILURE;
  }
}
