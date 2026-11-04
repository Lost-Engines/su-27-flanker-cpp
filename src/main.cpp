#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "platform/data_directory.h"
#include "platform/window.h"
#include "render/flight_view.h"
#include "render/models.h"
#include "render/raster.h"
#include "render/world.h"
#include "resources/font.h"
#include "resources/mission.h"

int main(int const argc, char const *const *const argv) {
  try {
    std::optional<std::filesystem::path> supplied;
    std::filesystem::path capture;
    std::string selected{"su27"};
    int scale{0}, frame_limit{0};
    bool remember{true}, model_view{false}, flight_mode{false};
    std::string mission_name{"t_freef.mis"};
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
      } else if(option == "--flight") {
        flight_mode = true;
      } else if(option == "--model") {
        selected = flanker::lower_ascii(value()); model_view = true;
      } else if(option == "--mission") {
        mission_name = value();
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
          << "Currently opens the original-data scene inspector.\n"
          << "--data-dir PATH  Squadron Commander's Edition 1.5 installation\n"
          << "--mission FILE   Initial mission (t_freef.mis)\n"
          << "--flight         Fly the selected mission with live cockpit instruments\n"
          << "--model NAME     Open the model inspector instead\n"
          << "--scale N        Integer window scale; 0 fits the desktop\n"
          << "--frames N       Exit after N rendered frames\n"
          << "--capture FILE   Write the last frame as PPM\n"
          << "--no-remember    Do not save the selected installation path\n"
          << "WASD/QE: move camera; drag/arrows: look; M: model/scene; PgUp/PgDn: model; Esc: exit\n";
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
    flanker::world_renderer world{data};
    flanker::bitmap_font const font{data.cockpit_archive.at("fint8x8.fnt")};
    std::filesystem::path mission_path{mission_name};
    if(!std::filesystem::is_regular_file(mission_path)) {
      std::filesystem::path mission_directory;
      for(auto const &entry : std::filesystem::directory_iterator{directory}) {
        if(entry.is_directory() && flanker::lower_ascii(entry.path().filename().string()) == "mission") {
          mission_directory = entry.path(); break;
        }
      }
      if(mission_directory.empty()) { throw flanker::format_error{"missing MISSION directory"}; }
      mission_path = flanker::find_file(mission_directory, mission_name);
    }
    auto const mission{flanker::decode_mission(flanker::read_file(mission_path))};
    flanker::vector3i camera_position{-1380720, 16000, -1310720};
    for(auto const &aircraft : mission.aircraft) {
      if(std::ranges::find(aircraft.skills, uint8_t{4}) != aircraft.skills.end() && !aircraft.route.empty()) {
        camera_position = aircraft.route.front().position;
        camera_position[1] = std::max(camera_position[1], 1600);
        break;
      }
    }
    std::unique_ptr<flanker::flight::player> player;
    std::unique_ptr<flanker::flight_view> flight;
    if(flight_mode) {
      player = std::make_unique<flanker::flight::player>(data, mission);
      flight = std::make_unique<flanker::flight_view>(data, directory);
    }
    bool paused{false};
    double accumulated{0}; unsigned phase{0};
    double camera_pitch{-1000}, camera_yaw{0};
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
      if(flight_mode) {
        if(display.pressed(GLFW_KEY_PAUSE) || display.pressed(GLFW_KEY_S)) { paused = !paused; accumulated = 0; }
        for(auto const &[key, action] : std::array<std::pair<int, flanker::flight::player_action>, 9>{{
          {GLFW_KEY_G, flanker::flight::player_action::gear}, {GLFW_KEY_F, flanker::flight::player_action::flaps},
          {GLFW_KEY_B, flanker::flight::player_action::airbrake}, {GLFW_KEY_K, flanker::flight::player_action::cobra},
          {GLFW_KEY_A, flanker::flight::player_action::autopilot}, {GLFW_KEY_H, flanker::flight::player_action::altitude_hold},
          {GLFW_KEY_1, flanker::flight::player_action::navigation}, {GLFW_KEY_BACKSPACE, flanker::flight::player_action::navigation_mode},
          {GLFW_KEY_GRAVE_ACCENT, flanker::flight::player_action::next_waypoint}}}) {
          if(display.pressed(key)) { player->action(action); }
        }
        bool const control{display.held(GLFW_KEY_LEFT_CONTROL) || display.held(GLFW_KEY_RIGHT_CONTROL)};
        auto &input{player->input}; input.held = 0; input.trim_held = 0;
        std::array<std::pair<int, uint16_t>, 8> const axes{{{GLFW_KEY_RIGHT, 1}, {GLFW_KEY_LEFT, 2}, {GLFW_KEY_UP, 4}, {GLFW_KEY_DOWN, 8}, {GLFW_KEY_KP_ADD, 16}, {GLFW_KEY_KP_SUBTRACT, 32}, {GLFW_KEY_Z, 64}, {GLFW_KEY_X, 128}}};
        if(!control) { for(auto const &[key, bit] : axes) { if(display.held(key)) { input.held |= bit; } } }
        if(control) {
          std::array<std::pair<int, uint16_t>, 6> const trims{{{GLFW_KEY_SLASH, 1}, {GLFW_KEY_COMMA, 2}, {GLFW_KEY_SEMICOLON, 4}, {GLFW_KEY_PERIOD, 8}, {GLFW_KEY_Z, 16}, {GLFW_KEY_X, 32}}};
          for(auto const &[key, bit] : trims) { if(display.held(key)) { input.trim_held |= bit; } }
          if(display.pressed(GLFW_KEY_T)) { input.trim_roll = 0; input.trim_pitch = 0; input.trim_rudder = 0; }
        }
        player->wheel_brakes(display.held(GLFW_KEY_W));
        for(auto const &[key, camera] : std::array<std::pair<int, flanker::flight_camera>, 4>{{
          {GLFW_KEY_F1, flanker::flight_camera::cockpit}, {GLFW_KEY_F2, flanker::flight_camera::outside},
          {GLFW_KEY_F3, flanker::flight_camera::tower}, {GLFW_KEY_F6, flanker::flight_camera::chase}}}) {
          if(display.pressed(key)) { flight->select(camera); }
        }
        uint32_t const modifiers{(display.held(GLFW_KEY_LEFT_SHIFT) ? 1U : 0U) | (display.held(GLFW_KEY_RIGHT_SHIFT) ? 2U : 0U) | (control ? 4U : 0U) | ((display.held(GLFW_KEY_LEFT_ALT) || display.held(GLFW_KEY_RIGHT_ALT)) ? 16U : 0U)};
        for(auto const &[key, code] : std::array<std::pair<int, int>, 14>{{
          {GLFW_KEY_KP_7, 0x47}, {GLFW_KEY_KP_8, 0x48}, {GLFW_KEY_KP_9, 0x49},
          {GLFW_KEY_KP_4, 0x4b}, {GLFW_KEY_KP_5, 0x4c}, {GLFW_KEY_KP_6, 0x4d},
          {GLFW_KEY_KP_1, 0x4f}, {GLFW_KEY_KP_2, 0x50}, {GLFW_KEY_KP_3, 0x51},
          {GLFW_KEY_KP_0, 0x52}, {GLFW_KEY_KP_DECIMAL, 0x53},
          {GLFW_KEY_KP_MULTIPLY, 0x37}, {GLFW_KEY_KP_DIVIDE, 0x74}, {GLFW_KEY_F9, 0x43}}}) {
          if(display.pressed(key)) { flight->key(code, modifiers); }
        }
        if(!paused) {
          accumulated += elapsed;
          while(accumulated >= 1.0 / 128) {
            if(phase == 0) { player->main_tick(); }
            player->movement_step(); phase = (phase + 1) & 7U; accumulated -= 1.0 / 128;
          }
        }
        auto const state{player->telemetry()}; flight->draw(frame, state, player->ticks(), phase);
        display.title("Su-27 Flanker C++ — " + mission.title + (paused ? " [paused]" : state.impacted ? " [ground impact]" : ""));
      } else {
        if(display.pressed(GLFW_KEY_PAGE_DOWN)) {
          index = (index + 1) % names.size();
        }
        if(display.pressed(GLFW_KEY_PAGE_UP)) {
          index = (index + names.size() - 1) % names.size();
        }
        if(display.pressed(GLFW_KEY_M)) { model_view = !model_view; }
        if(model_view && display.pressed(GLFW_KEY_S)) {
          shadows = !shadows;
        }
        display.capture(glfwGetWindowAttrib(display.get(), GLFW_FOCUSED) && glfwGetMouseButton(display.get(), GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS);
        if(model_view) {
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
          font.draw(frame, 8, 8, "MODEL INSPECTOR: " + selected, 15);
          font.draw(frame, 8, 464, "DRAG: ROTATE  WHEEL: ZOOM  PGUP/DN: MODEL  M: SCENE", 15);
        } else {
          camera_pitch += display.mouse_delta[1] * 6 + (display.held(GLFW_KEY_DOWN) - display.held(GLFW_KEY_UP)) * elapsed * 1600;
          camera_pitch = std::clamp(camera_pitch, -4000.0, 4000.0);
          camera_yaw = std::fmod(camera_yaw - display.mouse_delta[0] * 6 + (display.held(GLFW_KEY_LEFT) - display.held(GLFW_KEY_RIGHT)) * elapsed * 1600, 16384.0);
          flanker::basis3s basis{{{0, 0, 16384}, {0, -16384, 0}, {16384, 0, 0}}};
          flanker::rotate(basis, 1, static_cast<int32_t>(camera_yaw), data.trigonometry);
          flanker::rotate(basis, 0, static_cast<int32_t>(camera_pitch), data.trigonometry);
          double const speed{elapsed * (display.held(GLFW_KEY_LEFT_SHIFT) ? 320000 : 32000)};
          int const forward{display.held(GLFW_KEY_W) - display.held(GLFW_KEY_S)}, right{display.held(GLFW_KEY_D) - display.held(GLFW_KEY_A)};
          for(size_t i{0}; i < 3; ++i) {
            camera_position[i] = flanker::narrow32(int64_t{camera_position[i]} + static_cast<int64_t>(speed * (basis[2][i] * forward + basis[0][i] * right) / 16384));
          }
          camera_position[1] = std::max(32, flanker::narrow32(int64_t{camera_position[1]} + static_cast<int64_t>(speed * (display.held(GLFW_KEY_E) - display.held(GLFW_KEY_Q)))));
          flanker::view_context view;
          view.flags |= 0x200;
          auto const camera{flanker::camera_transform(view, camera_position, basis, {4000, 14000, -6000})};
          frame.clear(8);
          world.draw(view, camera, frame);
          font.draw(frame, 8, 8, "SCENE INSPECTOR: " + mission.title, 15);
          font.draw(frame, 8, 464, "WASD/QE: MOVE  DRAG/ARROWS: LOOK  SHIFT: FAST  M: MODELS", 15);
          display.title("Su-27 Flanker C++ — scene inspection: " + mission.title);
        }
      }
      display.present(frame.rgba(flight ? flight->palette() : data.palette));
      ++frames;
      if(frame_limit > 0 && frames >= static_cast<size_t>(frame_limit)) {
        break;
      }
    }
    if(!capture.empty() && frames > 0) {
      frame.save_ppm(capture, flight ? flight->palette() : data.palette);
    }
  } catch(std::exception const &error) {
    std::cerr << "Flanker: " << error.what() << '\n';
    return 1;
  }
  return 0;
}
