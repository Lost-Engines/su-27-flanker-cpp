#include <algorithm>
#include <iostream>
#include "resources/recording.h"
#include "resources/mission.h"

int main(int argc,char **argv) {
  using namespace flanker;
  try {
    if(argc != 2) { throw std::invalid_argument{"usage: flanker_recording_check FIXTURE"}; }
    auto const file{read_file(argv[1],512U * 1024U * 1024U)}; binary_reader input{binary_view{file}};
    auto const magic{input.take(4)}; if(std::string{magic.begin(),magic.end()} != "REC1") { throw format_error{"not a REC1 fixture"}; }
    input_recorder recorder; size_t ticks{0},keys{0},streams{0},playback_ticks{0},view_keys{0};
    while(input.remaining()) {
      switch(input.read<uint8_t>()) {
      case 0: recorder = input_recorder{}; break;
      case 1: { auto const code{input.read<uint8_t>()}; auto const mods{input.read<uint32_t>()}; recorder.key(code,mods); ++keys; break; }
      case 2: { recorded_controls v; for(auto &x : v) { x = input.read<int16_t>(); } recorder.controls(v); break; }
      case 3: {
        recorder.tick(); auto const expected{input.take(input.read<uint32_t>())}; ++ticks;
        if(!std::ranges::equal(recorder.output(),expected)) { throw format_error{"recorded bytes differ at tick " + std::to_string(ticks)}; } break;
      }
      case 4: {
        auto const raw{input.take(input.read<uint32_t>())}; auto const decoded{decode_recording(raw)};
        auto const end{input.read<uint32_t>()}, count{input.read<uint32_t>()}; if(decoded.end_tick != end || decoded.frames.size() != count) { throw format_error{"recording extent differs"}; }
        input_playback player{decoded}; recorded_controls expected{}; bytes expected_keys,actual_keys; size_t frame{0};
        for(auto const &f : decoded.frames) {
          if(f.tick != input.read<uint32_t>() || f.flags != input.read<uint8_t>()) { throw format_error{"frame header differs"}; }
          auto const keys{input.take(input.read<uint32_t>())}; if(!std::ranges::equal(f.keys,keys)) { throw format_error{"frame keys differ"}; }
          auto const mask{input.read<uint8_t>()};
          for(size_t j{0}; j < 8; ++j) {
            if(bool(mask & (1U << j)) != f.controls[j].has_value()) { throw format_error{"control mask differs"}; }
            if(f.controls[j] && *f.controls[j] != input.read<int16_t>()) { throw format_error{"control value differs"}; }
          }
        }
        for(uint32_t tick{0}; tick <= end; ++tick) {
          while(frame < decoded.frames.size() && decoded.frames[frame].tick == tick) {
            auto const &f{decoded.frames[frame++]}; for(auto code : f.keys) { if(code) { expected_keys.push_back(code); } }
            for(size_t j{0}; j < 8; ++j) { if(f.controls[j]) { expected[j] = *f.controls[j]; } }
          }
          player.apply(tick,[&](uint8_t code) { actual_keys.push_back(code); }); ++playback_ticks;
          if(player.controls != expected || actual_keys != expected_keys) { throw format_error{"recording playback differs"}; }
        }
        ++streams; break;
      }
      case 5: { auto const code{input.read<uint8_t>()}; auto const expected{input.read<uint8_t>()}; if((recorded_view_key(code) ? 0 : code) != expected) { throw format_error{"recorded camera filter differs"}; } ++view_keys; break; }
      default: throw format_error{"unknown recording fixture operation"};
      }
    }
    std::cout << ticks << " recorder ticks, " << keys << " key calls, " << streams << " streams, " << playback_ticks << " playback ticks and " << view_keys << " camera filter cases matched\n";
  } catch(std::exception const &error) { std::cerr << error.what() << '\n'; return 1; }
}
