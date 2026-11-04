#include "user_files.h"
#include <chrono>
#include <cstdlib>
#include <fstream>

namespace flanker {
std::filesystem::path user_data_directory() {
#ifdef _WIN32
  if(auto const *p = std::getenv("APPDATA"); p && *p) { return std::filesystem::path{p} / "Lost Engines" / "flanker-cpp"; }
#else
  if(auto const *p = std::getenv("XDG_DATA_HOME"); p && *p) { return std::filesystem::path{p} / "flanker-cpp"; }
  if(auto const *p = std::getenv("HOME"); p && *p) { return std::filesystem::path{p} / ".local" / "share" / "flanker-cpp"; }
#endif
  throw format_error{"no user data directory is available"};
}
std::filesystem::path user_config_directory() {
#ifdef _WIN32
  return user_data_directory();
#else
  if(auto const *p = std::getenv("XDG_CONFIG_HOME"); p && *p) { return std::filesystem::path{p} / "flanker-cpp"; }
  if(auto const *p = std::getenv("HOME"); p && *p) { return std::filesystem::path{p} / ".config" / "flanker-cpp"; }
  throw format_error{"no user configuration directory is available"};
#endif
}
std::filesystem::path save_user_file(std::string const &group,std::string const &prefix,std::string const &extension,std::span<uint8_t const> const contents) {
  auto const directory{user_data_directory() / group}; std::filesystem::create_directories(directory);
  auto const stamp{std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::system_clock::now().time_since_epoch()).count()};
  auto const path{directory / (prefix + "-" + std::to_string(stamp) + extension)};
  std::ofstream file{path,std::ios::binary | std::ios::out | std::ios::noreplace};
  if(!file) { throw format_error{"could not create " + path.string()}; }
  file.write(reinterpret_cast<char const *>(contents.data()),static_cast<std::streamsize>(contents.size())); file.close();
  if(!file) { std::filesystem::remove(path); throw format_error{"could not write " + path.string()}; }
  return path;
}
} // namespace flanker
