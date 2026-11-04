#include "recording.h"
#include <limits>

namespace flanker {
recording decode_recording(std::span<uint8_t const> const data) {
  binary_view const file{data,"recording"}; binary_reader input{file}; recording result;
  file.require(input.read<uint16_t>() == 13,"invalid section marker");
  while(input.remaining()) {
    for(;;) {
      auto const delta{input.read<uint8_t>()}; file.require(result.end_tick <= std::numeric_limits<uint32_t>::max() - delta,"tick overflow");
      result.end_tick += delta; if(delta != 255) { break; }
    }
    if(!input.remaining()) { break; }
    recording_frame frame; frame.tick = result.end_tick; frame.flags = input.read<uint8_t>();
    auto const keys{input.take(frame.flags & 15)}; frame.keys.assign(keys.begin(),keys.end());
    if(frame.flags & 128) {
      auto const mask{input.read<uint8_t>()}; file.require((frame.flags & 0x60) == 0x60,"unsupported control layout");
      for(size_t j{0}; j < 8; ++j) { if(mask & (1U << j)) { frame.controls[j] = input.read<int16_t>(); } }
    }
    if(frame.flags & 16) {
      auto const size{input.read<uint16_t>()}; recorded_packet packet; packet.first = input.read<uint32_t>(); packet.second = input.read<uint32_t>();
      auto const raw{input.take(size)}; packet.payload.assign(raw.begin(),raw.end()); frame.packet = std::move(packet);
    }
    result.frames.push_back(std::move(frame));
  }
  return result;
}

bool recorded_view_key(uint8_t const code) {
  if(code >= 0x3b && code <= 0x44) { return true; }
  switch(code) {
  case 0x52: case 0xd2: case 0x4f: case 0x50: case 0x51: case 0x4b: case 0x4c: case 0x4d:
  case 0x47: case 0x48: case 0x49: case 0x53: case 0x74: case 0x45: case 0x37: return true;
  default: return false;
  }
}
void input_recorder::flush() {
  data.push_back(delta); data.push_back(tag | 0x60);
  data.insert(data.end(),keys.begin(),keys.end()); data.insert(data.end(),changes.begin(),changes.end());
  delta = tag = 0; keys.clear(); changes.clear();
}
void input_recorder::key(uint8_t const code,uint32_t const modifiers) {
  if(!code || (code == 0x1f && !(modifiers & 0x30)) || ((code == 0x1e || code == 0x14) && (modifiers & 0x30))) { return; }
  keys.push_back(code); ++tag; if((tag & 15) == 15) { flush(); }
}
void input_recorder::controls(recorded_controls const &values) {
  uint8_t mask{0}; bytes words;
  auto const add{[&](size_t j,uint8_t bit) {
    last[j] = values[j]; mask |= bit; words.push_back(static_cast<uint8_t>(values[j])); words.push_back(static_cast<uint8_t>(static_cast<uint16_t>(values[j]) >> 8));
  }};
  for(size_t j{0}; j < 6; ++j) { if(last[j] != values[j]) { add(j,static_cast<uint8_t>(1U << j)); } }
  uint8_t bit{64};
  if(last[6] != values[6] || (correct_angles && last[7] != values[7])) { add(6,bit); bit = 128; }
  if(last[7] != values[7]) { add(7,bit); }
  if(mask) { tag |= 128; changes = {mask}; changes.insert(changes.end(),words.begin(),words.end()); }
}
void input_recorder::tick() {
  if(tag) { flush(); delta = 1; }
  else if(++delta == 255) { data.push_back(255); delta = 0; }
}
bytes input_recorder::finish() const {
  auto copy{*this}; if(copy.tag) { copy.flush(); } copy.data.push_back(copy.delta); return copy.data;
}
input_playback::input_playback(recording source) : source{std::move(source)} {
  for(auto const &frame : this->source.frames) { if(frame.packet) { throw format_error{"network recording requires network simulation"}; } }
}
bool input_playback::apply(uint32_t const tick,std::function<void(uint8_t)> const &key) {
  while(cursor < source.frames.size() && source.frames[cursor].tick <= tick) {
    auto const &frame{source.frames[cursor++]};
    for(auto code : frame.keys) { if(code && !(manual_camera && recorded_view_key(code))) { key(code); } }
    for(size_t j{0}; j < 8; ++j) { if(frame.controls[j]) { controls[j] = *frame.controls[j]; } }
  }
  return tick < source.end_tick || cursor < source.frames.size();
}
} // namespace flanker
