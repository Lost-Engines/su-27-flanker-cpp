#pragma once
#include "io/binary.h"

namespace flanker {
std::filesystem::path user_data_directory();
std::filesystem::path user_config_directory();
std::filesystem::path save_user_file(std::string const &group,std::string const &prefix,std::string const &extension,std::span<uint8_t const> contents);
} // namespace flanker
