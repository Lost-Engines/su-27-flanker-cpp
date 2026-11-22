#pragma once
#include "io/binary.h"

namespace flanker {
std::filesystem::path user_data_directory();
std::filesystem::path user_config_directory();
// Exclusive creation; an existing file is never replaced.
void write_new_file(std::filesystem::path const &path, std::span<uint8_t const> contents);
// Write a sibling temporary file, then replace the destination after completion.
void save_file(std::filesystem::path const &path, std::span<uint8_t const> contents);
std::filesystem::path save_user_file(std::string const &group, std::string const &prefix, std::string const &extension, std::span<uint8_t const> contents);
} // namespace flanker
