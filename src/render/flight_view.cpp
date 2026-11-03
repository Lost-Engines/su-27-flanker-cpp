#include "flight_view.h"
#include <algorithm>

namespace flanker {

flight_view::flight_view(game_data const &data, std::filesystem::path const &directory) : data{data}, world{data}, cockpit{data, directory} {
}

void flight_view::look(int const x_steps, int const y_steps) {
  head_x = std::clamp(head_x + x_steps * 320, -1280, 1280);
  head_y = std::clamp(head_y + y_steps * 160, -240, 780);
  head_y = head_y < 0 ? (head_y < -159 ? -240 : 0) : head_y / 160 * 160;
  if(std::abs(head_x) > 959 && head_y < -219) { head_y = -220; }
}

void flight_view::centre(bool const down) { head_x = 0; head_y = down ? -240 : 0; }

void flight_view::draw(framebuffer &target, flight::player_telemetry const &p, int32_t const tick) {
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
  view_context view; view.flags |= 0x200;
  auto const camera{camera_transform(view, position, basis, {4000, 14000, -6000})};
  target.clear(8); world.draw(view, camera, target); cockpit.draw(target, p, tick, head_x, head_y);
}

} // namespace flanker
