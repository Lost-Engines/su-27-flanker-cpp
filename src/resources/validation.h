#pragma once
#include <filesystem>
#include <string>
#include "resources/game_data.h"

namespace flanker {
std::string validate_resources(game_data const &data, std::filesystem::path const &directory);
} // namespace flanker
