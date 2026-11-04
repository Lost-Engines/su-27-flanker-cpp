#include "flight_view.h"
#include <algorithm>

namespace flanker {

flight_view::flight_view(game_data const &data, std::filesystem::path const &directory) : data{data}, world{data}, cockpit{data, directory}, time_of_day{data}, colours{data.palette} {
  world.sun_enabled = true;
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

void flight_view::draw(framebuffer &target, flight::player_telemetry const &p, int32_t const tick) {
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
  auto const camera{camera_transform(view, position, basis, lighting.direction)};
  target.clear(8); world.draw(view, camera, target); cockpit.draw(target, p, tick, head_x, head_y);
  effects.frame(lighting, p.g_load ? p.g_load : 1, world.glare, update_light, [&](game_palette const &palette) { colours = display_palette(palette); }, [] {});
}

} // namespace flanker
