#include "resource_bank.h"

namespace flanker {

resource_bank::resource_bank(std::filesystem::path const &directory) {
  /// Load the unpacked resources shipped with this build
  for(auto const &entry : std::filesystem::directory_iterator{directory}) {
    if(!entry.is_regular_file()) {
      throw format_error{"unexpected entry in resource directory: " + entry.path().string()};
    }
    auto const name{lower_ascii(entry.path().filename().string())};
    if(!contents.emplace(name, read_file(entry.path())).second) {
      throw format_error{"duplicate resource: " + name};
    }
  }
  if(contents.empty()) {
    throw format_error{"empty resource directory: " + directory.string()};
  }
}

bytes const &resource_bank::at(std::string const &name) const {
  auto const found{contents.find(lower_ascii(name))};
  if(found == contents.end()) {
    throw format_error{"resource not found: " + name};
  }
  return found->second;
}

std::map<std::string, bytes> const &resource_bank::members() const {
  return contents;
}

} // namespace flanker
