#include <algorithm>
#include <bit>
#include <cstdlib>
#include <iostream>
#include <set>
#include "platform/opengl_scene.h"
#include "platform/window.h"
#include "render/flight_view.h"

namespace {
void check(bool pass, char const *message) {
  if(!pass) {
    throw std::runtime_error{message};
  }
}
uint32_t rgba(uint8_t r, uint8_t g, uint8_t b) {
  return std::bit_cast<uint32_t>(std::array<uint8_t, 4>{r, g, b, 255});
}
}
int main(int argc, char const *const *argv) {
  using flanker::cockpit_renderer;
  using flanker::decode_mission;
  using flanker::draw_command;
  using flanker::drawing_kind;
  using flanker::find_file;
  using flanker::flight_camera;
  using flanker::flight_view;
  using flanker::format_error;
  using flanker::framebuffer;
  using flanker::game_data;
  using flanker::lower_ascii;
  using flanker::narrow16;
  using flanker::normalise14;
  using flanker::opengl_scene;
  using flanker::point2s;
  using flanker::read_file;
  using flanker::scene_backend;
  using flanker::vector3i;
  using flanker::vector3s;
  using flanker::window;
  std::cout << std::unitbuf;
  try {
    window display{1};
    glfwSwapInterval(0);
    opengl_scene renderer;
    for(auto size : {std::array<int, 2>{640, 480}, std::array<int, 2>{128, 96}, std::array<int, 2>{640, 480}}) {
      framebuffer frame{size[0], size[1]};
      frame.origin = {narrow16(size[0] / 2), narrow16(size[1] / 2)};
      frame.scene_palette[1] = {10, 20, 30};
      frame.scene_palette[2] = {255, 0, 0};
      frame.scene_palette[3] = {0, 255, 0};
      frame.scene_palette[4] = {0, 0, 255};
      frame.scene_palette[5] = {255, 255, 255};
      frame.clear(1);
      frame.write(0, 5);
      frame.write(frame.pixels.size() - 1, 2);
      auto const before{frame.rgba(frame.scene_palette)};
      renderer.draw(frame, {});
      check(frame.rgba(frame.scene_palette) == before, "initial image transfer lost pixels or flipped rows");
      draw_command triangle;
      triangle.points = {{-30, -30}, {30, -30}, {0, 30}};
      triangle.colour = 2;
      triangle.shades = {2, 3, 4};
      renderer.draw(frame, std::span{&triangle, size_t{1}});
      auto pixels{frame.rgba(frame.scene_palette)};
      std::set<uint32_t> interpolated;
      for(int y{size[1] / 2 - 30}; y <= size[1] / 2 + 30; ++y) {
        for(int x{size[0] / 2 - 30}; x <= size[0] / 2 + 30; ++x) {
          interpolated.insert(pixels[static_cast<size_t>(y * size[0] + x)]);
        }
      }
      check(interpolated.size() > 500, "vertex colours were not interpolated");
      auto const middle{static_cast<size_t>(size[1] / 2 * size[0] + size[0] / 2)};
      auto const colour{std::bit_cast<std::array<uint8_t, 4>>(pixels[middle])};
      check(colour[0] > 20 && colour[1] > 20 && colour[2] > 20, "smooth triangle missing from centre");
      draw_command cover;
      cover.points = {{-5, -5}, {5, -5}, {5, 5}, {-5, 5}};
      cover.colour = 5;
      renderer.draw(frame, std::span{&cover, size_t{1}});
      check(frame.rgba(frame.scene_palette)[middle] == rgba(255, 255, 255), "painter ordering failed");
      cover.radial = true;
      cover.colour = 4;
      cover.points = {{-25, -25}, {25, -25}, {25, 25}, {-25, 25}};
      renderer.draw(frame, std::span{&cover, size_t{1}});
      auto const faded{std::bit_cast<std::array<uint8_t, 4>>(frame.rgba(frame.scene_palette)[middle])};
      check(faded[2] > 230 && faded[0] < 40, "plume centre did not blend over previous geometry");
      frame.write(middle, 2);
      check(frame.rgba(frame.scene_palette)[middle] == rgba(255, 0, 0), "indexed cockpit did not cover the scene");
      framebuffer copy{size[0], size[1]};
      copy.inherit_backend(frame);
      copy.copy_span(0, frame, 0, frame.pixels.size());
      check(copy.rgba(copy.scene_palette) == frame.rgba(frame.scene_palette), "mirror/TV copy lost true colours");
      if(frame.width == 640) {
        display.present(frame.rgba(frame.scene_palette));
      }
      check(glGetError() == GL_NO_ERROR, "renderer did not restore presentation state");
    }
    // Ground-detail batches may begin outside the viewport while later marks
    // remain visible. Smooth must use the same clipped sample as Flat.
    size_t ground_cases{0};
    auto const ground_case{[&](point2s size, point2s first, uint8_t background){
      int const w{size[0]};
      int const h{size[1]};
      int const ox{w / 2};
      int const oy{h / 2};
      framebuffer reference{w, h};
      framebuffer smooth{w, h};
      for(size_t i{0}; i < 256; ++i) {
        reference.scene_palette[i] = {static_cast<uint8_t>(i), static_cast<uint8_t>(255 - i), static_cast<uint8_t>(i * 71)};
      }
      smooth.scene_palette = reference.scene_palette;
      reference.clear(background);
      smooth.clear(background);
      draw_command marks;
      marks.kind = drawing_kind::ground_detail;
      marks.ground_bitmaps[1] = {3, 0, 3, 0, 1, 0, 1, 0, 1, 0, 0xe0, 0xa0, 0xe0};
      marks.ground_marks = {{0, first[0], first[1]}, {0, 0, 0},
        {1, narrow16(-ox), narrow16(-oy)}, {1, narrow16(w - ox - 1), narrow16(-oy)},
        {1, narrow16(-ox), narrow16(h - oy - 1)}, {1, narrow16(w - ox - 1), narrow16(h - oy - 1)}};
      reference.draw(std::span{&marks, size_t{1}});
      renderer.draw(smooth, std::span{&marks, size_t{1}});
      check(smooth.rgba(smooth.scene_palette) == reference.rgba(reference.scene_palette), "Smooth ground-detail edge pixels differ from Flat");
      ++ground_cases;
    }};
    // Exercise every sample direction/background at main-view and mirror sizes.
    // One 4K case retains the large-stride check without repeating full image
    // uploads, readbacks and RGBA comparisons for the entire matrix at 4K.
    for(auto size : {point2s{640, 480}, point2s{128, 96}}) {
      int const w{size[0]};
      int const h{size[1]};
      int const ox{w / 2};
      int const oy{h / 2};
      for(auto first : {point2s{narrow16(-ox - 1), 0}, point2s{narrow16(w - ox), 0},
                        point2s{0, narrow16(-oy - 1)}, point2s{0, narrow16(h - oy)},
                        point2s{narrow16(220 - ox), narrow16(-oy - 1)}, point2s{narrow16(226 - ox), narrow16(h - oy)}, point2s{0, 0}}) {
        for(uint8_t background : {uint8_t{8}, uint8_t{220}, uint8_t{226}}) {
          ground_case(size, first, background);
        }
      }
    }
    ground_case({3840, 2160}, {-1921, 0}, 226);
    std::cout << ground_cases << " ground-detail edge cases match Flat rendering\n";
    if(argc > 1) {
      game_data const data{argv[1], false, true};
      auto const directory{std::filesystem::path{argv[1]}};
      std::filesystem::path missions;
      for(auto const &entry : std::filesystem::directory_iterator{directory}) {
        if(entry.is_directory() && lower_ascii(entry.path().filename().string()) == "mission") {
          missions = entry.path();
          break;
        }
      }
      if(missions.empty()) {
        throw format_error{"missing mission directory"};
      }
      flanker::simulation::mission_runtime run{data, decode_mission(read_file(find_file(missions, "t_freef.mis")))};
      for(int j{0}; j < 256; ++j) {
        run.step();
      }
      run.take_events();
      struct observed_scene final : scene_backend {
        opengl_scene &renderer;
        size_t subviews{0};
        size_t clipped_ground_batches{0};
        explicit observed_scene(opengl_scene &renderer) : renderer{renderer} {}
        void draw(framebuffer &frame, std::span<draw_command const> commands) override {
          if(frame.width < 640) {
            ++subviews;
          }
          for(auto const &c : commands) {
            if(!c.ground_marks.empty()) {
              auto const first{c.ground_marks.front()};
              int const x{first[1] + frame.origin[0]};
              int const y{first[2] + frame.origin[1]};
              if(x < 0 || x >= frame.width || y < 0 || y >= frame.height) {
                ++clipped_ground_batches;
              }
            }
          }
          renderer.draw(frame, commands);
        }
      } backend{renderer};
      framebuffer frame;
      frame.backend = &backend;
      frame.scene_palette = data.palette;
      flight_view flight{data};
      auto &e{run.presentation_state()};
      e.put<uint8_t>(0x4645d0, 3);
      for(auto camera : {flight_camera::cockpit, flight_camera::outside, flight_camera::chase, flight_camera::tower, flight_camera::tactical_map, flight_camera::cockpit}) {
        flight.select(camera);
        flight.draw(frame, run);
        display.present(frame.rgba(flight.palette()));
      }
      cockpit_renderer cockpit{data};
      auto const p{run.telemetry()};
      auto scene{run.scene()};
      for(int mode{0}; mode < 6; ++mode) {
        e.put(0x481d2c, mode);
        if(mode == 3) {
          e.put<uint16_t>(0x481b80, 16);
          e.put<int8_t>(0x481c55, 3);
          e.put<int8_t>(0x481c54, 0);
          vector3i const target{p.position[0] + p.basis[0][0] * 8, 0, p.position[2] + p.basis[0][2] * 8};
          e.set_vector(0x481c42, target);
          e.set_vector(0x481c20, target);
          e.put<int16_t>(0x481c1e, 1);
          e.put<int16_t>(0x481c1c, 0);
          e.put(0x481c38, 1);
          e.set_vector(0x481be2, normalise14(vector3s{p.basis[0][0], -8000, p.basis[0][2]}).first);
        }
        for(int head : {64, -240}) {
          cockpit.draw(frame, p, e.get(0x462b70), 0, head, &e, &scene);
          display.present(frame.rgba(flight.palette()));
        }
      }
      // A paused aircraft near the airfield: orbit with keypad 4 and 6 while
      // keeping simulation time fixed, as in the reported flight crash.
      auto orbit{p};
      orbit.position = {-78400, 1024, -38400};
      flight_view orbit_view{data};
      orbit_view.select(flight_camera::outside);
      auto const clipped_before{backend.clipped_ground_batches};
      // The offending pose is eleven left steps from the initial outside view.
      // Render it, then a right step, rather than drawing all 64 intermediate
      // frames of the original interactive reproduction.
      for(int step{0}; step < 11; ++step) {
        orbit_view.key(0x4b, 0x3c);
      }
      orbit_view.draw(frame, orbit, 0);
      check(backend.clipped_ground_batches > clipped_before, "camera orbit did not exercise off-screen ground sampling");
      orbit_view.key(0x4d, 0x3c);
      orbit_view.draw(frame, orbit, 0);
      std::cout << "2 paused orbit views passed with " << backend.clipped_ground_batches - clipped_before << " clipped ground samples\n";
      check(backend.subviews > 3, "mirror and TV scenes were not rendered");
      std::cout << "18 integrated views, " << backend.subviews << " mirror/TV scene calls passed\n";
    }
    std::cout << "OpenGL scene: image transfer, smooth colours, painter order, indexed overlays, subviews and presentation passed\n";
  } catch(std::exception const &error) {
    std::cerr << error.what() << '\n';
    return EXIT_FAILURE;
  }
}
