#pragma once
#include <memory>
#include "render/raster.h"
namespace flanker {
// Uses the current window's compatibility context and a private colour target.
class opengl_scene final : public scene_backend {
public:
  opengl_scene();
  ~opengl_scene() override;
  void draw(framebuffer &target, std::span<draw_command const> commands) override;
private:
  struct implementation;
  std::unique_ptr<implementation> state;
};
} // namespace flanker
