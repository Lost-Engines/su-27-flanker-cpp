#include <algorithm>
#include <bit>
#include <iostream>
#include <set>
#include "platform/opengl_scene.h"
#include "platform/window.h"
#include "render/flight_view.h"

namespace {
void check(bool pass,char const *message) { if(!pass) { throw std::runtime_error{message}; } }
uint32_t rgba(uint8_t r,uint8_t g,uint8_t b) { return std::bit_cast<uint32_t>(std::array<uint8_t,4>{r,g,b,255}); }
}
int main(int argc,char const *const *argv) {
  using namespace flanker;
  try {
    window display{1}; opengl_scene renderer;
    for(auto size : {std::array<int,2>{640,480},std::array<int,2>{128,96},std::array<int,2>{640,480}}) {
      framebuffer frame{size[0],size[1]}; frame.origin = {narrow16(size[0]/2),narrow16(size[1]/2)};
      frame.scene_palette[1] = {10,20,30}; frame.scene_palette[2] = {255,0,0}; frame.scene_palette[3] = {0,255,0}; frame.scene_palette[4] = {0,0,255}; frame.scene_palette[5] = {255,255,255};
      frame.clear(1); frame.write(0,5); frame.write(frame.pixels.size()-1,2);
      auto const before{frame.rgba(frame.scene_palette)}; renderer.draw(frame,{});
      check(frame.rgba(frame.scene_palette)==before,"initial image transfer lost pixels or flipped rows");
      draw_command triangle; triangle.points = {{-30,-30},{30,-30},{0,30}}; triangle.colour = 2; triangle.shades = {2,3,4};
      renderer.draw(frame,std::span{&triangle,size_t{1}});
      auto pixels{frame.rgba(frame.scene_palette)};
      check(std::set<uint32_t>{pixels.begin(),pixels.end()}.size()>500,"vertex colours were not interpolated");
      auto const middle{static_cast<size_t>(size[1]/2*size[0]+size[0]/2)};
      auto const colour{std::bit_cast<std::array<uint8_t,4>>(pixels[middle])};
      check(colour[0]>20 && colour[1]>20 && colour[2]>20,"smooth triangle missing from centre");
      draw_command cover; cover.points = {{-5,-5},{5,-5},{5,5},{-5,5}}; cover.colour = 5;
      renderer.draw(frame,std::span{&cover,size_t{1}}); check(frame.rgba(frame.scene_palette)[middle]==rgba(255,255,255),"painter ordering failed");
      cover.radial = true; cover.colour = 4; cover.points = {{-25,-25},{25,-25},{25,25},{-25,25}};
      renderer.draw(frame,std::span{&cover,size_t{1}}); auto const faded{std::bit_cast<std::array<uint8_t,4>>(frame.rgba(frame.scene_palette)[middle])};
      check(faded[2]>230 && faded[0]<40,"plume centre did not blend over previous geometry");
      frame.write(middle,2); check(frame.rgba(frame.scene_palette)[middle]==rgba(255,0,0),"indexed cockpit did not cover the scene");
      framebuffer copy{size[0],size[1]}; copy.inherit_backend(frame); copy.copy_span(0,frame,0,frame.pixels.size());
      check(copy.rgba(copy.scene_palette)==frame.rgba(frame.scene_palette),"mirror/TV copy lost true colours");
      if(frame.width==640) { display.present(frame.rgba(frame.scene_palette)); } check(glGetError()==GL_NO_ERROR,"renderer did not restore presentation state");
    }
    if(argc>1) {
      game_data const data{argv[1],false,true}; auto const directory{std::filesystem::path{argv[1]}};
      std::filesystem::path missions;
      for(auto const &entry : std::filesystem::directory_iterator{directory}) { if(entry.is_directory() && lower_ascii(entry.path().filename().string())=="mission") { missions = entry.path(); break; } }
      if(missions.empty()) { throw format_error{"missing mission directory"}; }
      simulation::mission_runtime run{data,decode_mission(read_file(find_file(missions,"t_freef.mis")))};
      for(int j{0}; j<256; ++j) { run.step(); } run.take_events();
      struct observed_scene final : scene_backend {
        opengl_scene &renderer; size_t subviews{0};
        explicit observed_scene(opengl_scene &renderer) : renderer{renderer} {}
        void draw(framebuffer &frame,std::span<draw_command const> commands) override {
          if(frame.width<640) { ++subviews; } renderer.draw(frame,commands);
        }
      } backend{renderer};
      framebuffer frame; frame.backend = &backend; frame.scene_palette = data.palette;
      flight_view flight{data,directory}; auto &e{run.presentation_state()}; e.put<uint8_t>(0x4645d0,3);
      for(auto camera : {flight_camera::cockpit,flight_camera::outside,flight_camera::chase,flight_camera::tower,flight_camera::tactical_map,flight_camera::cockpit}) {
        flight.select(camera); flight.draw(frame,run); display.present(frame.rgba(flight.palette()));
      }
      cockpit_renderer cockpit{data,directory}; auto const p{run.telemetry()}; auto scene{run.scene()};
      for(int mode{0}; mode<6; ++mode) {
        e.put(0x481d2c,mode);
        if(mode==3) {
          e.put<uint16_t>(0x481b80,16); e.put<int8_t>(0x481c55,3); e.put<int8_t>(0x481c54,0);
          vector3i const target{p.position[0]+p.basis[0][0]*8,0,p.position[2]+p.basis[0][2]*8};
          e.set_vector(0x481c42,target); e.set_vector(0x481c20,target); e.put<int16_t>(0x481c1e,1); e.put<int16_t>(0x481c1c,0);
          e.put(0x481c38,1); e.set_vector(0x481be2,normalise14(vector3s{p.basis[0][0],-8000,p.basis[0][2]}).first);
        }
        for(int head : {64,-240}) { cockpit.draw(frame,p,e.get(0x462b70),0,head,&e,&scene); display.present(frame.rgba(flight.palette())); }
      }
      check(backend.subviews>3,"mirror and TV scenes were not rendered");
      std::cout << "18 integrated views, " << backend.subviews << " mirror/TV scene calls passed\n";
    }
    std::cout << "OpenGL scene: image transfer, smooth colours, painter order, indexed overlays, subviews and presentation passed\n";
  } catch(std::exception const &error) { std::cerr << error.what() << '\n'; return 1; }
}
