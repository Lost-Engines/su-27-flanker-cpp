#include "window.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace flanker {

glfw_runtime::glfw_runtime() {
  glfwSetErrorCallback([](int const code, char const *const message) {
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
      int x{0}, y{0}, width{0}, height{0};
      glfwGetMonitorWorkarea(monitor, &x, &y, &width, &height);
      fit = std::max(1, std::min(width / 640, (height - 48) / 480));
    }
  }
  handle.reset(glfwCreateWindow(640 * fit, 480 * fit, "Su-27 Flanker C++", nullptr, nullptr));
  if(!handle) {
    throw std::runtime_error{"cannot create the Flanker window"};
  }
  glfwSetWindowUserPointer(handle.get(), this);
  glfwSetKeyCallback(handle.get(), [](GLFWwindow *const target, int const key, int, int const action, int) {
    if(key >= 0 && key <= GLFW_KEY_LAST && action == GLFW_PRESS) {
      static_cast<window *>(glfwGetWindowUserPointer(target))->presses[static_cast<size_t>(key)] = true;
    }
  });
  glfwSetScrollCallback(handle.get(), [](GLFWwindow *const target, double, double const y) {
    static_cast<window *>(glfwGetWindowUserPointer(target))->wheel_delta += y;
  });
  glfwSetCursorPosCallback(handle.get(), [](GLFWwindow *const target, double const x, double const y) {
    auto &self{*static_cast<window *>(glfwGetWindowUserPointer(target))};
    if(self.captured && self.previous_cursor_valid) {
      self.mouse_delta[0] += x - self.previous_cursor[0];
      self.mouse_delta[1] += y - self.previous_cursor[1];
    }
    self.previous_cursor = {x, y};
    self.previous_cursor_valid = true;
  });
  glfwSetWindowFocusCallback(handle.get(), [](GLFWwindow *const target, int const focused) {
    if(!focused) {
      static_cast<window *>(glfwGetWindowUserPointer(target))->capture(false);
    }
  });
  glfwMakeContextCurrent(handle.get());
  glfwSwapInterval(1);
  glGenTextures(1, &texture);
  glBindTexture(GL_TEXTURE_2D, texture);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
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
  mouse_delta = {0, 0}; wheel_delta = 0;
  glfwPollEvents();
  return !glfwWindowShouldClose(handle.get());
}

void window::present(std::span<uint32_t const> const pixels) {
  if(pixels.size() != 640 * 480) {
    throw std::invalid_argument{"display image is not 640 by 480"};
  }
  int width{0}, height{0};
  glfwGetFramebufferSize(handle.get(), &width, &height);
  if(width <= 0 || height <= 0) {
    return;
  }
  double const available{std::min(width / 640.0, height / 480.0)};
  double const fit{available >= 1 ? std::floor(available) : available};
  int const shown_width{std::max(1, static_cast<int>(640 * fit))}, shown_height{std::max(1, static_cast<int>(480 * fit))};
  glViewport(0, 0, width, height);
  glClearColor(0, 0, 0, 1);
  glClear(GL_COLOR_BUFFER_BIT);
  glViewport((width - shown_width) / 2, (height - shown_height) / 2, shown_width, shown_height);
  glBindTexture(GL_TEXTURE_2D, texture);
  glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 640, 480, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
  glBegin(GL_TRIANGLE_STRIP);
  glTexCoord2f(0, 0); glVertex2f(-1, 1);
  glTexCoord2f(0, 1); glVertex2f(-1, -1);
  glTexCoord2f(1, 0); glVertex2f(1, 1);
  glTexCoord2f(1, 1); glVertex2f(1, -1);
  glEnd();
  glfwSwapBuffers(handle.get());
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
