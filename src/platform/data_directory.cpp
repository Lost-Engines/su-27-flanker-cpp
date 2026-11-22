#include "data_directory.h"
#include <vector>
#ifdef _WIN32
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#endif // _WIN32
#include "io/binary.h"

namespace flanker {
namespace {

std::filesystem::path program_path() {
  /// Resolve the running binary independently of the working directory or launch shortcut
#ifdef _WIN32
  std::vector<wchar_t> buffer(512);
  for(;;) {
    auto const length{GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()))};
    if(!length) {
      throw format_error{"cannot locate the running application"};
    }
    if(length < buffer.size()) {
      return std::filesystem::canonical(std::filesystem::path{buffer.data(), buffer.data() + length});
    }
    if(buffer.size() >= 32768) {
      throw format_error{"application path is too long"};
    }
    buffer.resize(buffer.size() * 2);
  }
#elif defined(__APPLE__)
  uint32_t size{0};
  _NSGetExecutablePath(nullptr, &size);
  std::vector<char> buffer(size);
  if(_NSGetExecutablePath(buffer.data(), &size) != 0) {
    throw format_error{"cannot locate the running application"};
  }
  return std::filesystem::canonical(buffer.data());
#else
  return std::filesystem::canonical("/proc/self/exe");
#endif // _WIN32
}

} // anonymous namespace

std::filesystem::path bundled_data_directory() {
  /// Use only the resources installed beside this executable
  auto const directory{program_path().parent_path() / "assets"};
  for(auto const *file : {"tables/flight.tbl", "tables/editor.tbl", "tables/map_palette.rgb", "mission/t_freef.mis"}) {
    if(!std::filesystem::is_regular_file(directory / file)) {
      throw format_error{"bundled game data is missing from " + directory.string() + "; extract the complete release package alongside the application"};
    }
  }
  return directory;
}

} // namespace flanker
