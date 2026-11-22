#include "window.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace flanker {

std::optional<uint8_t> flight_key_code(int const key) {
  if(key >= GLFW_KEY_1 && key <= GLFW_KEY_9) {
    return static_cast<uint8_t>(key - GLFW_KEY_1 + 2);
  }
  if(key >= GLFW_KEY_F1 && key <= GLFW_KEY_F10) {
    return static_cast<uint8_t>(key - GLFW_KEY_F1 + 0x3b);
  }
  std::array<uint8_t, 26> constexpr letters{0x1e, 0x30, 0x2e, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32, 0x31, 0x18, 0x19, 0x10, 0x13, 0x1f, 0x14, 0x16, 0x2f, 0x11, 0x2d, 0x15, 0x2c};
  if(key >= GLFW_KEY_A && key <= GLFW_KEY_Z) {
    return letters[static_cast<size_t>(key - GLFW_KEY_A)];
  }
  switch(key) {
  case GLFW_KEY_ESCAPE:
    return 1;
  case GLFW_KEY_0:
    return 0x0b;
  case GLFW_KEY_MINUS:
    return 0x0c;
  case GLFW_KEY_EQUAL:
    return 0x0d;
  case GLFW_KEY_BACKSPACE:
    return 0x0e;
  case GLFW_KEY_TAB:
    return 0x0f;
  case GLFW_KEY_LEFT_BRACKET:
    return 0x1a;
  case GLFW_KEY_RIGHT_BRACKET:
    return 0x1b;
  case GLFW_KEY_ENTER:
    return 0x1c;
  case GLFW_KEY_LEFT_CONTROL:
    return 0x1d;
  case GLFW_KEY_SEMICOLON:
    return 0x27;
  case GLFW_KEY_APOSTROPHE:
    return 0x28;
  case GLFW_KEY_GRAVE_ACCENT:
    return 0x29;
  case GLFW_KEY_LEFT_SHIFT:
    return 0x2a;
  case GLFW_KEY_BACKSLASH:
    return 0x2b;
  case GLFW_KEY_COMMA:
    return 0x33;
  case GLFW_KEY_PERIOD:
    return 0x34;
  case GLFW_KEY_SLASH:
    return 0x35;
  case GLFW_KEY_RIGHT_SHIFT:
    return 0x36;
  case GLFW_KEY_KP_MULTIPLY:
    return 0x37;
  case GLFW_KEY_LEFT_ALT:
    return 0x38;
  case GLFW_KEY_SPACE:
    return 0x39;
  case GLFW_KEY_CAPS_LOCK:
    return 0x3a;
  case GLFW_KEY_NUM_LOCK:
    return 0x45;
  case GLFW_KEY_SCROLL_LOCK:
    return 0x46;
  case GLFW_KEY_KP_7:
    return 0x47;
  case GLFW_KEY_KP_8:
    return 0x48;
  case GLFW_KEY_KP_9:
    return 0x49;
  case GLFW_KEY_KP_SUBTRACT:
    return 0x4a;
  case GLFW_KEY_KP_4:
    return 0x4b;
  case GLFW_KEY_KP_5:
    return 0x4c;
  case GLFW_KEY_KP_6:
    return 0x4d;
  case GLFW_KEY_KP_ADD:
    return 0x4e;
  case GLFW_KEY_KP_1:
    return 0x4f;
  case GLFW_KEY_KP_2:
    return 0x50;
  case GLFW_KEY_KP_3:
    return 0x51;
  case GLFW_KEY_KP_0:
    return 0x52;
  case GLFW_KEY_KP_DECIMAL:
    return 0x53;
  case GLFW_KEY_F11:
    return 0x57;
  case GLFW_KEY_F12:
    return 0x58;
  case GLFW_KEY_KP_ENTER:
    return 0x66;
  case GLFW_KEY_HOME:
    return 0x67;
  case GLFW_KEY_UP:
    return 0x68;
  case GLFW_KEY_PAGE_UP:
    return 0x69;
  case GLFW_KEY_RIGHT_CONTROL:
    return 0x6a;
  case GLFW_KEY_LEFT:
    return 0x6b;
  case GLFW_KEY_RIGHT:
    return 0x6d;
  case GLFW_KEY_END:
    return 0x6f;
  case GLFW_KEY_DOWN:
    return 0x70;
  case GLFW_KEY_PAGE_DOWN:
    return 0x71;
  case GLFW_KEY_INSERT:
    return 0x72;
  case GLFW_KEY_DELETE:
    return 0x73;
  case GLFW_KEY_KP_DIVIDE:
    return 0x74;
  case GLFW_KEY_RIGHT_ALT:
    return 0x75;
  default:
    return {};
  }
}

glfw_runtime::glfw_runtime() {
  glfwSetErrorCallback([](int const code, char const *const message){
    std::cerr << "GLFW " << code << ": " << message << '\n';
  });
  if(!glfwInit()) {
    throw std::runtime_error{"cannot initialise a desktop display"};
  }
}

glfw_runtime::~glfw_runtime() {
  glfwTerminate();
}

window::window(int const scale) {
  /// Present the software image with square pixels, following the other Lost Engines ports.
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
  glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
  int fit{scale > 0 ? scale : 1};
  if(scale == 0) {
    if(auto *monitor{glfwGetPrimaryMonitor()}) {
      int x{0};
      int y{0};
      int width{0};
      int height{0};
      glfwGetMonitorWorkarea(monitor, &x, &y, &width, &height);
      fit = std::max(1, std::min(width / 640, (height - 48) / 480));
    }
  }
  handle.reset(glfwCreateWindow(640 * fit, 480 * fit, "Su-27 Flanker C++", nullptr, nullptr));
  if(!handle) {
    throw std::runtime_error{"cannot create the Flanker window"};
  }
  glfwSetWindowUserPointer(handle.get(), this);
  glfwSetKeyCallback(handle.get(), [](GLFWwindow *const target, int const key, int, int const action, int const mods){
    // Compositors usually handle this, but some pass Alt+F4 to the client.
    if(key == GLFW_KEY_F4 && (mods & GLFW_MOD_ALT)) {
      if(action == GLFW_PRESS) {
        glfwSetWindowShouldClose(target, GLFW_TRUE);
      }
      return;
    }
    if(key >= 0 && key <= GLFW_KEY_LAST) {
      auto &self{*static_cast<window *>(glfwGetWindowUserPointer(target))};
      self.keys.push_back({key, action});
      if(action == GLFW_PRESS) {
        self.presses[static_cast<size_t>(key)] = true;
      }
    }
  });
  glfwSetCharCallback(handle.get(), [](GLFWwindow *const target, unsigned int const codepoint){
    static_cast<window *>(glfwGetWindowUserPointer(target))->characters.push_back(codepoint);
  });
  glfwSetMouseButtonCallback(handle.get(), [](GLFWwindow *const target, int const button, int const action, int){
    if(button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
      static_cast<window *>(glfwGetWindowUserPointer(target))->clicked = true;
    }
  });
  glfwSetScrollCallback(handle.get(), [](GLFWwindow *const target, double, double const y){
    static_cast<window *>(glfwGetWindowUserPointer(target))->wheel_delta += y;
  });
  glfwSetCursorPosCallback(handle.get(), [](GLFWwindow *const target, double const x, double const y){
    auto &self{*static_cast<window *>(glfwGetWindowUserPointer(target))};
    if(self.captured && self.previous_cursor_valid) {
      self.mouse_delta[0] += x - self.previous_cursor[0];
      self.mouse_delta[1] += y - self.previous_cursor[1];
    }
    self.previous_cursor = {x, y};
    self.previous_cursor_valid = true;
  });
  glfwSetWindowFocusCallback(handle.get(), [](GLFWwindow *const target, int const focused){
    if(!focused) {
      auto &self{*static_cast<window *>(glfwGetWindowUserPointer(target))};
      self.capture(false);
      self.focus_lost = true;
    }
  });
  glfwMakeContextCurrent(handle.get());
  glfwSwapInterval(1);
  glGenTextures(1, &texture);
  glBindTexture(GL_TEXTURE_2D, texture);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  // OpenGL 1.2 token omitted by the Windows system GL 1.1 header.
  GLint constexpr clamp_to_edge{0x812f};
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, clamp_to_edge);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, clamp_to_edge);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 640, 480, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
  if(glGetError() != GL_NO_ERROR) {
    throw std::runtime_error{"cannot allocate the display texture"};
  }
  glDisable(GL_DITHER);
  glEnable(GL_TEXTURE_2D);
  glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
  glfwShowWindow(handle.get());
}

window::~window() {
  glDeleteTextures(1, &texture);
}

bool window::poll() {
  presses.fill(false);
  keys.clear();
  characters.clear();
  focus_lost = false;
  clicked = false;
  mouse_delta = {0, 0};
  wheel_delta = 0;
  glfwPollEvents();
  return !glfwWindowShouldClose(handle.get());
}

void window::present(std::span<uint32_t const> const pixels) {
  if(pixels.size() != 640 * 480) {
    throw std::invalid_argument{"display image is not 640 by 480"};
  }
  int width{0};
  int height{0};
  glfwGetFramebufferSize(handle.get(), &width, &height);
  if(width <= 0 || height <= 0) {
    return;
  }
  auto const area{viewport()};
  glViewport(0, 0, width, height);
  glClearColor(0, 0, 0, 1);
  glClear(GL_COLOR_BUFFER_BIT);
  glViewport(area[0], area[1], area[2], area[3]);
  glBindTexture(GL_TEXTURE_2D, texture);
  glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 640, 480, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
  glBegin(GL_TRIANGLE_STRIP);
  glTexCoord2f(0, 0);
  glVertex2f(-1, 1);
  glTexCoord2f(0, 1);
  glVertex2f(-1, -1);
  glTexCoord2f(1, 0);
  glVertex2f(1, 1);
  glTexCoord2f(1, 1);
  glVertex2f(1, -1);
  glEnd();
  // Submit the frame before EGL hands its buffer to the Wayland compositor.
  // NVIDIA can otherwise present black despite a correct framebuffer. A flush
  // is sufficient; waiting for GPU completion here would stall every frame.
  glFlush();
  glfwSwapBuffers(handle.get());
}

std::array<int, 4> window::viewport() const {
  int width{0};
  int height{0};
  glfwGetFramebufferSize(handle.get(), &width, &height);
  double const available{std::min(width / 640.0, height / 480.0)};
  double const fit{available >= 1 ? std::floor(available) : available};
  int const w{std::max(1, static_cast<int>(640 * fit))};
  int const h{std::max(1, static_cast<int>(480 * fit))};
  return {(width - w) / 2, (height - h) / 2, w, h};
}

std::optional<std::array<int, 2>> window::pointer() const {
  if(captured) {
    return {};
  }
  int width{0};
  int height{0};
  int pixels_x{0};
  int pixels_y{0};
  glfwGetWindowSize(handle.get(), &width, &height);
  glfwGetFramebufferSize(handle.get(), &pixels_x, &pixels_y);
  if(width <= 0 || height <= 0 || pixels_x <= 0 || pixels_y <= 0) {
    return {};
  }
  double x{0};
  double y{0};
  glfwGetCursorPos(handle.get(), &x, &y);
  auto const area{viewport()};
  x = x * pixels_x / width - area[0];
  y = y * pixels_y / height - (pixels_y - area[1] - area[3]);
  if(x < 0 || y < 0 || x >= area[2] || y >= area[3]) {
    return {};
  }
  return std::array<int, 2>{static_cast<int>(x * 640 / area[2]), static_cast<int>(y * 480 / area[3])};
}

void window::title(std::string const &text) {
  glfwSetWindowTitle(handle.get(), text.c_str());
}

void window::capture(bool const enabled) {
  if(captured != enabled) {
    captured = enabled;
    previous_cursor_valid = false;
    glfwSetInputMode(handle.get(), GLFW_CURSOR, enabled ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
  }
}

bool window::held(int const key) const {
  return glfwGetKey(handle.get(), key) == GLFW_PRESS;
}

bool window::pressed(int const key) const {
  return key >= 0 && key <= GLFW_KEY_LAST && presses[static_cast<size_t>(key)];
}

GLFWwindow *window::get() const {
  return handle.get();
}

} // namespace flanker
