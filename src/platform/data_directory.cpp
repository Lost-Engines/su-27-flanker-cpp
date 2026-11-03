#include "data_directory.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#endif
#include "io/binary.h"

namespace flanker {
namespace {

std::filesystem::path preference_path() {
#ifdef _WIN32
  if(auto const *base{std::getenv("APPDATA")}) {
    return std::filesystem::path{base} / "Lost Engines" / "flanker-cpp" / "data-directory";
  }
#else
  if(auto const *base{std::getenv("XDG_CONFIG_HOME")}; base != nullptr && *base != '\0') {
    return std::filesystem::path{base} / "flanker-cpp" / "data-directory";
  }
  if(auto const *base{std::getenv("HOME")}) {
    return std::filesystem::path{base} / ".config" / "flanker-cpp" / "data-directory";
  }
#endif
  return {};
}

bool contains_game(std::filesystem::path const &directory) {
  if(!std::filesystem::is_directory(directory)) {
    return false;
  }
  try {
    find_file(directory, "fsim.lbb"); find_file(directory, "shplib.lbb");
    return true;
  } catch(format_error const &) {
    return false;
  }
}

std::filesystem::path choose_folder() {
#ifdef _WIN32
  BROWSEINFOW options{};
  options.lpszTitle = L"Choose your Su-27 Flanker 1.5 installation";
  options.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
  auto const folder{SHBrowseForFolderW(&options)};
  if(!folder) {
    return {};
  }
  std::array<wchar_t, MAX_PATH> path{};
  bool const success{SHGetPathFromIDListW(folder, path.data()) != 0};
  CoTaskMemFree(folder);
  return success ? std::filesystem::path{path.data()} : std::filesystem::path{};
#else
  /// The shell command is fixed; no user-provided path is interpolated into it.
#ifdef __APPLE__
  char const *const command{"osascript -e 'POSIX path of (choose folder with prompt \"Choose your Su-27 Flanker 1.5 installation\")'"};
#else
  char const *const command{"if command -v zenity >/dev/null 2>&1; then zenity --file-selection --directory --title='Choose your Su-27 Flanker 1.5 installation'; elif command -v kdialog >/dev/null 2>&1; then kdialog --getexistingdirectory . --title 'Choose your Su-27 Flanker 1.5 installation'; fi"};
#endif
  auto *const stream{popen(command, "r")};
  if(!stream) {
    return {};
  }
  std::string path;
  std::array<char, 1024> buffer;
  while(std::fgets(buffer.data(), static_cast<int>(buffer.size()), stream) != nullptr) {
    path += buffer.data();
  }
  if(pclose(stream) != 0) {
    return {};
  }
  while(!path.empty() && (path.back() == '\n' || path.back() == '\r')) {
    path.pop_back();
  }
  return path;
#endif
}

} // namespace

std::filesystem::path select_data_directory(std::optional<std::filesystem::path> const &supplied) {
  if(supplied) {
    return std::filesystem::absolute(*supplied);
  }
  auto const saved{preference_path()};
  if(!saved.empty()) {
    std::ifstream file{saved};
    std::string path;
    if(std::getline(file, path) && contains_game(path)) {
      return path;
    }
  }
  for(auto const &candidate : {std::filesystem::path{"data"}, std::filesystem::current_path()}) {
    if(contains_game(candidate)) {
      return std::filesystem::absolute(candidate);
    }
  }
  auto const chosen{choose_folder()};
  if(chosen.empty()) {
    throw format_error{"no installation selected; use --data-dir PATH or select its folder at startup"};
  }
  return chosen;
}

void remember_data_directory(std::filesystem::path const &directory) {
  auto const path{preference_path()};
  if(path.empty()) {
    return;
  }
  std::error_code error;
  std::filesystem::create_directories(path.parent_path(), error);
  if(error) {
    return;
  }
  auto temporary{path}; temporary += ".tmp";
  {
    std::ofstream file{temporary};
    file << std::filesystem::absolute(directory).string() << '\n';
    if(!file) {
      return;
    }
  }
  std::filesystem::rename(temporary, path, error);
}

} // namespace flanker
