#include "simulation/detail/mission_runtime_state.h"

namespace flanker::simulation {

void mission_runtime::implementation::connect_input() {
  keys.system_key = [this](uint32_t code) { player.system_key(code); };
  keys.reload_payload = [this] {
    std::array<std::array<uint16_t,2>,12> pairs;
    for(uint32_t i{0}; i < pairs.size(); ++i) { pairs[i] = {e.get<uint16_t>(0x481ed2 + i * 4),e.get<uint16_t>(0x481ed4 + i * 4)}; }
    auto const loaded{payloads::load(pairs,weapons)}; e.put<uint16_t>(0x481e6d,loaded.changed);
    for(uint32_t i{0}; i < loaded.slots.size(); ++i) {
      auto const &slot{loaded.slots[i]}; e.put<int16_t>(0x481e79 + i * 6,slot.quantity); e.put<uint32_t>(0x481e7b + i * 6,slot.weapon ? weapons.at(slot.weapon).address : 0);
    }
  };
  keys.refill_countermeasures = [this] { for(uint32_t i{0}; i < 5; ++i) { e.put(0x463850 + i * 4,i < 3 ? 0 : 32); } };
  keys.jettison = [this] { return deployment.jettison(0x481e6d,player_address); };
  keys.smoke = [this] {
    if(!e.get<uint32_t>(0x4621a0) && !e.get<uint32_t>(0x4621a4)) {
      auto const first{make_trail(player_address,12,2,0,0,false,e.vector(0x4638c8))}; e.put<uint32_t>(0x4621a0,first);
      auto const second{make_trail(player_address,9,2,0,0,false,e.vector(0x4638d0))}; e.put<uint32_t>(0x4621a4,second);
      e.register_actor(first); e.register_actor(second);
    } else {
      for(uint32_t slot : {0x4621a0U,0x4621a4U}) { if(auto const p = e.get<uint32_t>(slot)) { e.reference(p + 0xb7,0); } e.put<uint32_t>(slot,0); }
    }
  };
  keys.sound_options = [this] { record(runtime_event::kind::settings,{0}); };
  keys.calibrate = [this] { record(runtime_event::kind::settings,{1}); };
  keys.switch_camera = [this] { auto const camera{e.get<uint32_t>(0x46596c)}; e.put<uint32_t>(0x465970,camera); record(runtime_event::kind::camera_input,{0,narrow32(camera),0,e.get(0x462da0)}); };
  keys.next_camera = [this](uint32_t camera) { record(runtime_event::kind::camera_input,{1,narrow32(camera),0,e.get(0x462da0)}); };
  keys.camera_key = [this](uint32_t camera,uint8_t code) { record(runtime_event::kind::camera_input,{2,narrow32(camera),code,e.get(0x462da0)}); };
  keys.lower_view = [this](uint8_t code) { record(runtime_event::kind::camera_input,{3,0,code,e.get(0x462da0)}); };
}

void mission_runtime::implementation::read_input() {
  input.held = e.get<uint8_t>(0x462a42); input.trim_held = e.get<uint8_t>(0x462a43);
  input.throttle = e.get<int16_t>(0x462a3a); input.trim_roll = e.get<int16_t>(0x462a3c); input.trim_pitch = e.get<int16_t>(0x462a3e); input.trim_rudder = e.get<int16_t>(0x462a40);
}

} // namespace flanker::simulation
