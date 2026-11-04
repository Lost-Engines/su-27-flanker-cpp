#include "flight_view.h"
#include <algorithm>

namespace flanker {

flight_view::flight_view(game_data const &data, std::filesystem::path const &directory) : data{data}, world{data}, animation{data}, cameras{data}, cockpit{data, directory}, time_of_day{data}, colours{data.palette} {
  world.sun_enabled = true;
  auto &c{cameras};
  c.blocks.emplace(0x462000, data.image.read(0x462000, 0x4000));
  for(auto const &[address, size] : std::array<std::pair<uint32_t, size_t>, 7>{{
    {0x47e900, 0x2600}, {subject_address, 0x110}, {0x482300, 0x200}, {0x484d80, 0x100},
    {0x4cfe40, 0x40}, {0x51ae00, 0x220}, {0x20f10000, 24}}}) { c.blocks.emplace(address, bytes(size)); }
  for(uint32_t i{0}; i < data.metadata.size(); ++i) { c.put<int16_t>(0x47e9ac + i * 18, data.metadata[i].radius); }
  c.put<uint32_t>(0x51ae7c, subject_address); c.put<uint32_t>(0x482450, subject_address);
  c.put(subject_address + 4, 1);
  for(auto const &[address, table] : std::array<std::pair<uint32_t, uint32_t>, 2>{{{0x484dc0, 0x45eb30}, {0x51ae68, 0x45eb60}}}) {
    c.put<uint32_t>(address, table); c.put<uint16_t>(address + 4, 0x1010); c.put<uint16_t>(address + 6, 0x100); c.put<int16_t>(address + 12, 64);
  }
  c.put<int16_t>(0x484dce, -1365); c.put<int16_t>(0x484dd0, 455);
  c.put<uint32_t>(0x20f10000, 0x45e5e0); c.put<int16_t>(0x20f10000 + 20, -1);
  c.actor_class = [](uint32_t) { return 0x3006U; };
  c.lookup = [](int16_t) { return subject_address; };
  auto const palette{data.image.read(0x47e380, 708)}; std::copy(palette.begin(), palette.end(), lighting.palette.begin());
  auto const parameters{data.image.read(0x462c88, 256)};
  for(size_t i{0}; i < world.parameters.size(); ++i) { world.parameters[i] = binary_view{parameters}.read<int16_t>(i * 2); }
}

std::array<rgb, 256> const &flight_view::palette() const {
  return colours;
}

void flight_view::look(int const x_steps, int const y_steps) {
  head_x = std::clamp(head_x + x_steps * 320, -1280, 1280);
  head_y = std::clamp(head_y + y_steps * 160, -240, 780);
  head_y = head_y < 0 ? (head_y < -159 ? -240 : 0) : head_y / 160 * 160;
  if(std::abs(head_x) > 959 && head_y < -219) { head_y = -220; }
}

void flight_view::centre(bool const down) { head_x = 0; head_y = down ? -240 : 0; }

void flight_view::select(flight_camera const camera) {
  if(camera_mode == camera) { cycle_subject = true; }
  else {
    if(camera_mode == flight_camera::outside) { cameras.outside_key(controller(), 1); }
    else if(camera_mode == flight_camera::chase) { cameras.chase_key(controller(), 1); }
    camera_mode = camera; camera_changed = true; cycle_subject = false;
  }
}

flight_camera flight_view::selected() const { return camera_mode; }

uint32_t flight_view::controller() const {
  switch(camera_mode) {
  case flight_camera::outside: return 0x484dc0;
  case flight_camera::tower: return 0x20f10000;
  case flight_camera::chase: return 0x51ae68;
  default: return 0;
  }
}

void flight_view::key(int const code, uint32_t const modifiers) {
  if(camera_mode != flight_camera::cockpit) { camera_keys.emplace_back(code, modifiers); return; }
  switch(code) {
  case 0x47: look(-1, 1); break;
  case 0x48: look(0, 1); break;
  case 0x49: look(1, 1); break;
  case 0x4b: look(-1, 0); break;
  case 0x4c: centre(); break;
  case 0x4d: look(1, 0); break;
  case 0x4f: look(-1, -1); break;
  case 0x50: look(0, -1); break;
  case 0x51: look(1, -1); break;
  case 0x52: case 0x53: centre(true); break;
  default: break;
  }
}

void flight_view::update_camera(flight::player_telemetry const &p, int32_t const tick, unsigned const sub_tick) {
  auto &c{cameras};
  c.set_basis(subject_address + 0x13, p.basis); c.set_basis(subject_address + 0x31, p.basis);
  c.set_vector(subject_address + 0x25, p.position); c.set_vector(subject_address + 0x43, p.position);
  c.set_vector(subject_address + 0x95, p.velocity); c.put(subject_address + 0x7f, p.model);
  c.put<uint32_t>(subject_address + 0x87, p.visuals.actor_flags | 0x8000); c.put<uint8_t>(subject_address + 18, p.visuals.side);
  c.put<uint8_t>(0x4643fc, p.visuals.side); c.put(0x462b70, tick);
  c.put(0x462b90, sub_tick ? tick - 1 : tick); c.put(0x462b94, sub_tick);
  auto const address{controller()};
  auto const command{[&](int code) {
    if(camera_mode == flight_camera::chase) { c.chase_key(address, code); }
    else if(camera_mode == flight_camera::outside) { c.outside_key(address, code); }
    else if(camera_mode == flight_camera::tower) { c.tower_key(address, code); }
  }};
  if(camera_mode == flight_camera::tower) {
    if(cycle_subject || (camera_changed && c.get<int16_t>(address + 20) < 0)) { c.tower_location(address); c.put<int16_t>(address + 20, 0); }
  } else if(address) {
    if(camera_changed) { c.initialise(address, command); }
    else if(cycle_subject) { c.next(address, command); }
  }
  for(auto const &[code, modifiers] : camera_keys) { c.put<uint32_t>(0x462da0, modifiers); command(code); }
  camera_keys.clear(); c.put(0x462da0, 0); camera_changed = false; cycle_subject = false;
  if(camera_mode == flight_camera::outside) { c.outside_frame(address); }
  else if(camera_mode == flight_camera::chase) { c.chase_frame(address); }
  else if(camera_mode == flight_camera::tower) { c.tower_frame(address); }
}

void flight_view::draw(framebuffer &target, flight::player_telemetry const &p, int32_t const tick, unsigned const sub_tick) {
  update_camera(p, tick, sub_tick);
  auto const update_light{[&] {
    return time_of_day.update(lighting, p.mission_time, [&] { cockpit.brightness(time_of_day.panel_brightness(static_cast<uint32_t>(p.mission_time))); }) != 0;
  }};
  if(!light_initialised) { update_light(); colours = display_palette(lighting.palette); light_initialised = true; }
  world.clouds.create(p.cloud_type, p.cloud_base, p.weather_seed); world.sun_strength = lighting.sun_strength;
  world.parameters[0] = lighting.night_colour; world.parameters[5] = lighting.first_glow; world.parameters[6] = lighting.second_glow;
  basis3s basis{p.basis[2], {}, p.basis[0]};
  for(size_t i{0}; i < 3; ++i) { basis[1][i] = narrow16(-p.basis[1][i]); }
  vector3i position{p.position}; auto const eye{data.image.read(0x4638b0, 6)};
  for(size_t k{0}; k < 3; ++k) {
    int64_t sum{0};
    for(size_t j{0}; j < 3; ++j) { sum += p.basis[j][k] * binary_view{eye}.read<int16_t>(j * 2); }
    position[k] = narrow32(int64_t{position[k]} + narrow16(narrow32(sum) >> 14));
  }
  rotate(basis, 1, divide(head_x * 5461, 1280), data.trigonometry);
  rotate(basis, 0, divide((head_y - 64) * 3727, 780), data.trigonometry);
  view_context view; view.flags = static_cast<uint16_t>(0x3200 | lighting.view_flags); view.ambient = lighting.ambient; view.diffuse = lighting.diffuse;
  std::vector<actor_view> actors;
  if(camera_mode != flight_camera::cockpit) {
    position = cameras.vector<int32_t>(0x51aed0 + 0xb3); basis = cameras.basis(0x51aed0 + 0xa1);
    actor_view actor; actor.model = p.model; actor.flags = p.visuals.actor_flags | 0x8000; actor.type = 0x3006;
    actor.pose.basis = p.basis; actor.pose.position = p.position;
    actor.compose = [&](model_transform &transform, std::vector<int16_t> &parameters) {
      aircraft_appearance appearance;
      appearance.flags = p.visuals.model_flags; appearance.side = p.visuals.side; appearance.exhaust = p.visuals.exhaust;
      appearance.actuators.desired = p.visuals.actuator_demand; appearance.actuators.values = p.actuators;
      appearance.speed = p.speed; appearance.alpha = p.angle_of_attack; appearance.mach = p.mach; appearance.airborne = p.regime != 0; appearance.stores = p.visuals.stores;
      player_appearance input; input.damaged = p.visuals.damaged; input.controls = p.visuals.controls;
      input.nozzle = p.visuals.nozzle; input.rpm = p.rpm[0]; input.indicated_alpha = p.angle_of_attack;
      shape_pose pose; pose.transform = transform; animation.player(appearance, pose, input);
      transform = pose.transform; parameters.assign(pose.parameters.begin(), pose.parameters.begin() + pose.count);
    };
    actors.push_back(std::move(actor));
  }
  auto const camera{camera_transform(view, position, basis, lighting.direction)};
  target.clear(8); world.draw(view, camera, target, true, actors);
  if(camera_mode == flight_camera::cockpit) { cockpit.draw(target, p, tick, head_x, head_y); }
  effects.frame(lighting, camera_mode == flight_camera::cockpit ? (p.g_load ? p.g_load : 1) : 2, world.glare, update_light, [&](game_palette const &palette) { colours = display_palette(palette); }, [] {});
}

} // namespace flanker
