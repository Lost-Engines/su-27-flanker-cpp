#include <chrono>
#include <iostream>
#include <thread>
#include "platform/audio_output.h"

int main(int argc,char **argv) {
  try {
    if(argc != 3) { throw std::invalid_argument{"usage: flanker_audio_device_check INSTALL MISSION"}; }
    flanker::game_data data{argv[1]}; flanker::simulation::mission_runtime mission{data,flanker::decode_mission(flanker::read_file(argv[2]))};
    flanker::audio_output output{data,true};
    for(int frame{0}; frame<24; ++frame) {
      for(int j{0}; j<8; ++j) { mission.step(); }
      if(frame==3) { mission.key(0x22); } // Gear sound request and delayed voice.
      auto const events{mission.take_events()}; output.update(mission,events,false);
      std::this_thread::sleep_for(std::chrono::milliseconds{25});
    }
    if(output.mixed_blocks()<2) { throw std::runtime_error{"null device did not consume sound blocks"}; }
    std::cout << output.mixed_blocks() << " original-size blocks mixed through the null playback device\n";
  } catch(std::exception const &e) { std::cerr << e.what() << '\n'; return 1; }
}
