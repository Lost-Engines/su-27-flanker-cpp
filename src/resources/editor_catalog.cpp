#include "editor_catalog.h"

namespace flanker {
namespace {
std::filesystem::path checked_editor(std::filesystem::path const &directory) {
  auto const path{find_file(directory,"su27.exe")}; auto const bytes{read_file(path)};
  uint64_t fingerprint{14695981039346656037ULL};
  for(auto const byte : bytes) { fingerprint = (fingerprint ^ byte) * 1099511628211ULL; }
  if(bytes.size() != 519680 || fingerprint != 0xb6adbda7a1c758c1ULL) {
    throw format_error{"the mission editor requires Squadron Commander's Edition 1.5 SU27.EXE"};
  }
  return path;
}
std::string label(executable const &image,uint32_t address,size_t length) {
  auto const bytes{image.read(address,length)}; binary_view const view{bytes}; auto text{view.string(0,length)};
  if(auto const end = text.find('\0'); end != std::string::npos) { text.resize(end); } return text;
}
}
editor_catalog::editor_catalog(std::filesystem::path const &directory) {
  executable const image{checked_editor(directory)};
  for(size_t i{0}; i < aircraft.size(); ++i) {
    auto &a{aircraft[i]}; auto const pointer{binary_view{image.read(0x45c670 + static_cast<uint32_t>(i) * 4,4)}.read<uint32_t>(0)};
    auto const bytes{image.read(pointer,44)}; binary_view const record{bytes};
    a.name = label(image,i < 14 ? pointer : binary_view{image.read(0x45c6e0 + static_cast<uint32_t>(i) * 4,4)}.read<uint32_t>(0),i < 14 ? 10 : 32);
    a.limits = {record.read<uint16_t>(12),record.read<uint16_t>(14),record.read<uint16_t>(16),record.read<uint16_t>(18),record.read<uint16_t>(20),record.read<uint16_t>(22),record.read<uint16_t>(24)};
    a.fuel_capacity = record.read<uint32_t>(30); a.sorties = record.read<uint16_t>(38);
    auto preset{record.read<uint32_t>(40)};
    for(size_t j{0}; j < 128; ++j,preset += 72) {
      auto const raw{image.read(preset,72)}; binary_view const row{raw};
      if(!raw.front()) { break; }
      payload_preset p{label(image,preset,20),row.read<uint16_t>(20),row.read<uint16_t>(22),{}};
      for(size_t k{0}; k < 12; ++k) { p.payloads.push_back({row.read<uint16_t>(24+k*4),row.read<uint16_t>(26+k*4)}); }
      while(!p.payloads.empty() && !p.payloads.back()[0]) { p.payloads.pop_back(); }
      a.presets.push_back(std::move(p));
      if(j == 127) { throw format_error{"unterminated editor payload list"}; }
    }
  }
}
} // namespace flanker
