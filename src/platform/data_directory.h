#pragma once
#include <filesystem>
#include <optional>

namespace flanker {

std::filesystem::path select_data_directory(std::optional<std::filesystem::path> const &supplied);
void remember_data_directory(std::filesystem::path const &directory);

} // namespace flanker
