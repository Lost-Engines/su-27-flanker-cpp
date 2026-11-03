#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <vector>
#include "platform/data_directory.h"
#include "platform/window.h"
#include "render/models.h"
#include "render/raster.h"

int main(int const argc, char const *const *const argv) {
  try {
    std::optional<std::filesystem::path> supplied;
    std::filesystem::path capture;
    std::string selected{"su27"};
    int scale{0}, frame_limit{0};
    bool remember{true};
    for(int i{1}; i < argc; ++i) {
      std::string const option{argv[i]};
      auto const value{[&]() -> std::string {
        if(++i >= argc) {
          throw std::invalid_argument{"missing value for " + option};
        }
        return argv[i];
      }};
      if(option == "--data-dir") {
        supplied = value();
      } else if(option == "--model") {
        selected = flanker::lower_ascii(value());
      } else if(option == "--scale") {
        scale = std::stoi(value());
        if(scale < 0 || scale > 8) {
          throw std::invalid_argument{"scale must be 0 through 8"};
        }
      } else if(option == "--frames") {
        frame_limit = std::stoi(value());
        if(frame_limit < 1) {
          throw std::invalid_argument{"frames must be positive"};
        }
      } else if(option == "--capture") {
        capture = value();
      } else if(option == "--no-remember") {
        remember = false;
      } else if(option == "--help") {
        std::cout << "Su-27 Flanker C++ — reconstruction in progress\n"
          << "Currently opens the original-data model renderer.\n"
          << "--data-dir PATH  Squadron Commander's Edition 1.5 installation\n"
          << "--model NAME     Initial model (su27)\n"
          << "--scale N        Integer window scale; 0 fits the desktop\n"
          << "--frames N       Exit after N rendered frames\n"
          << "--capture FILE   Write the last frame as PPM\n"
          << "--no-remember    Do not save the selected installation path\n"
          << "Mouse drag/arrows: rotate; wheel: zoom; PgUp/PgDn: model; S: shadows; Esc: exit\n";
        return 0;
      } else {
        throw std::invalid_argument{"unknown option: " + option};
      }
    }
    auto const directory{flanker::select_data_directory(supplied)};
    flanker::game_data const data{directory};
    if(remember) {
      flanker::remember_data_directory(directory);
    }
    if(!data.models.contains(selected)) {
      throw std::invalid_argument{"unknown model: " + selected};
    }
    std::vector<std::string> names;
    for(auto const &[name, model] : data.models) {
      static_cast<void>(model);
      names.push_back(name);
    }
    auto index{static_cast<size_t>(std::find(names.begin(), names.end(), selected) - names.begin())};
    flanker::window display{scale};
    flanker::framebuffer frame;
    flanker::model_renderer renderer{data, {}};
    renderer.globals[0] = 1;
    std::array<double, 3> angles{1500, 2100, 1500};
    double zoom{2};
    bool shadows{false};
    double previous{glfwGetTime()};
    size_t frames{0};
    while(display.poll()) {
      if(display.pressed(GLFW_KEY_ESCAPE)) {
        break;
      }
      double const now{glfwGetTime()}, elapsed{std::min(.1, now - previous)};
      previous = now;
      if(display.pressed(GLFW_KEY_PAGE_DOWN)) {
        index = (index + 1) % names.size();
      }
      if(display.pressed(GLFW_KEY_PAGE_UP)) {
        index = (index + names.size() - 1) % names.size();
      }
      if(display.pressed(GLFW_KEY_S)) {
        shadows = !shadows;
      }
      display.capture(glfwGetWindowAttrib(display.get(), GLFW_FOCUSED) && glfwGetMouseButton(display.get(), GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS);
      angles[0] += display.mouse_delta[1] * 8 + (display.held(GLFW_KEY_DOWN) - display.held(GLFW_KEY_UP)) * elapsed * 2000;
      angles[1] += display.mouse_delta[0] * 8 + (display.held(GLFW_KEY_RIGHT) - display.held(GLFW_KEY_LEFT)) * elapsed * 2000;
      for(auto &angle : angles) {
        angle = std::fmod(angle, 16384.0);
      }
      zoom = std::clamp(zoom * std::pow(1.15, -display.wheel_delta), 1.1, 30.0);
      selected = names[index];
      auto const radius{data.models.at(selected).nodes.at(0).radius};
      flanker::model_transform transform;
      for(size_t axis{0}; axis < 3; ++axis) {
        flanker::rotate(transform.basis, axis, static_cast<int32_t>(angles[axis]), data.trigonometry);
      }
      transform.position = {0, 0, std::max(100, static_cast<int32_t>(radius * zoom))};
      renderer.reset();
      renderer.flags = shadows;
      renderer.light_distance = radius / 2;
      renderer.view.shadows = shadows;
      renderer.view.shadow_basis = {{{16384, 0, 0}, {-6000, 0, -4000}, {0, 0, 16384}}};
      renderer.view.shadow_position = {0, -std::max(100, radius / 4), 0};
      renderer.draw(selected, transform, {}, 0, true);
      frame.clear(8); frame.draw(renderer.commands);
      display.title("Su-27 Flanker C++ — model preview: " + selected + " | Drag: rotate, wheel: zoom, PgUp/PgDn: model, S: shadow");
      display.present(frame.rgba(data.palette));
      ++frames;
      if(frame_limit > 0 && frames >= static_cast<size_t>(frame_limit)) {
        break;
      }
    }
    if(!capture.empty() && frames > 0) {
      frame.save_ppm(capture, data.palette);
    }
  } catch(std::exception const &error) {
    std::cerr << "Flanker: " << error.what() << '\n';
    return 1;
  }
  return 0;
}
