#include "aircraft.h"
#include "flight/actuators.h"
#include "math/attitude.h"

namespace flanker::simulation::detail {

void initialise_aircraft(world_state &e, uint32_t const a, vector3i const &position,
  int16_t const heading, uint32_t const definition, std::span<uint8_t const> const descriptor,
  uint32_t const route, int16_t const index, uint32_t const leader,
  game_data const &data, weapon_catalogue const &weapons) {
  if(descriptor.size() != 68) { throw format_error{"invalid aircraft descriptor"}; }
  for(uint32_t i{0}; i < descriptor.size(); ++i) { e.put<uint8_t>(a + 0xa6 + i, descriptor[i]); }
  e.put<uint32_t>(a + 0xfb, definition); e.put<uint32_t>(a + 0x103, route); e.reference(a + 0x171, leader);
  e.put<int16_t>(a + 0x175, 0); e.put<uint8_t>(a + 0xa1, 255); e.put<uint16_t>(a + 0xf9, 0);
  uint32_t const model{e.get<uint32_t>(definition)};
  e.put<uint32_t>(a + 0x87, (e.get<uint16_t>(0x47e9b2 + (model & 511) * 18) & 2047) | 0x17000);
  e.put<uint8_t>(a + 0xea, descriptor[1]); e.put<int16_t>(a + 0x101, descriptor[6]); e.put<uint8_t>(a + 0x12, descriptor[2]);
  int16_t const speed{route ? e.get<int16_t>(route + 12) : int16_t{0}}; e.put(a + 0x91, speed); e.put<int16_t>(a + 0xef, speed);
  auto basis{identity_basis()}; rotate(basis, 1, heading, data.trigonometry); e.set_basis(a + 0x13, basis); e.set_vector(a + 0x25, position);
  vector3s velocity; for(size_t i{0}; i < 3; ++i) { velocity[i] = narrow16(basis[0][i] * speed >> 14); } e.set_vector(a + 0x95, velocity);
  for(uint32_t offset : {0xebU, 0xedU, 0x177U, 0x179U, 0x17bU, 0xf3U, 0xf5U, 0xf7U}) { e.put<int16_t>(a + offset, 0); }
  flight::actuator_values limits; for(uint32_t i{0}; i < limits.size(); ++i) { limits[i] = e.get<int16_t>(0x465948 + i * 2); }
  bool const ground{position[1] < 320}; auto const animation{flight::actuators::initialise(ground ? 1 : 0, e.get(0x462b70), limits)};
  e.put<uint16_t>(a + 0x107, animation.desired); e.put<uint16_t>(a + 0x109, animation.changing); e.put(a + 0x10b, animation.tick);
  for(uint32_t i{0}; i < limits.size(); ++i) { e.put<int16_t>(a + 0x10f + i * 2, animation.values[i]); }
  if(ground) { e.put(a + 0x29, e.get(definition + 0x3b)); e.put<int16_t>(a + 0xff, 0); }
  else { e.put<int16_t>(a + 0xff, leader ? 0 : index ? index : 1); }
  auto precise_position{e.vector<int32_t>(a + 0x25)}; for(auto &v : precise_position) { v = shift_left(v, 3); } e.set_vector(a + 0x73, precise_position);
  basis3i precise_basis; for(size_t j{0}; j < 3; ++j) { for(size_t i{0}; i < 3; ++i) { precise_basis[j][i] = basis[j][i] * 8; } } e.set_basis(a + 0x4f, precise_basis);
  e.set_basis(a + 0x31, basis); e.set_vector(a + 0x43, e.vector<int32_t>(a + 0x25));
  std::array<std::array<uint16_t, 2>, 12> pairs; binary_view const raw{descriptor};
  for(size_t i{0}; i < pairs.size(); ++i) { pairs[i] = {raw.read<uint16_t>(20 + i * 4), raw.read<uint16_t>(22 + i * 4)}; }
  auto payload{payloads::load(pairs, weapons)}; payload.selected_slot = e.get<int16_t>(a + 0x123);
  auto const layout{e.get<uint32_t>(definition + 0x5b)}; e.put<uint32_t>(a + 0x125, layout);
  auto const result{payload.select_definition(40, weapons, e.get<uint16_t>(layout))};
  e.put<uint16_t>(a + 0x11d, payload.changed); e.put<uint32_t>(a + 0x11f, weapons.at(payload.selected).address); e.put<int16_t>(a + 0x123, payload.selected_slot);
  for(uint32_t i{0}; i < payload.slots.size(); ++i) { e.put<int16_t>(a + 0x129 + i * 6, payload.slots[i].quantity); e.put<uint32_t>(a + 0x12b + i * 6, weapons.at(payload.slots[i].weapon).address); }
  if(result) { e.put<uint8_t>(a + 0x8c, e.get<uint8_t>(a + 0x8c) | 0x42); }
}

void move_aircraft(world_state &e, uint32_t const a, bool const fine) {
  auto const offset{a + (fine ? 0x73U : 0x25U)}; auto position{e.vector<int32_t>(offset)}; auto const velocity{e.vector(a + 0x95)};
  for(size_t i{0}; i < 3; ++i) { position[i] = narrow32(int64_t{position[i]} + velocity[i]); } e.set_vector(offset, position);
  if(fine) { for(auto &v : position) { v >>= 3; } e.set_vector(a + 0x25, position); }
  e.put<int16_t>(a + 0xf3, e.get<int16_t>(a + 0x1f8));
  for(auto const &[out, request] : std::array<std::pair<uint32_t, uint32_t>, 2>{{{0xf7, 0x1fc}, {0xf5, 0x1fa}}}) {
    int16_t const current{e.get<int16_t>(a + out)}, desired{e.get<int16_t>(a + request)}, delta{narrow16((desired - current) >> 1)};
    e.put<int16_t>(a + out, delta == 0 || delta == -1 ? desired : current + delta);
  }
  std::array<std::array<int, 3>, 3> const turns{{{1, 2, e.get<int16_t>(a + 0x1f8)}, {0, 2, -e.get<int16_t>(a + 0xf5)}, {0, 1, e.get<int16_t>(a + 0xf7)}}};
  if(fine) {
    auto basis{e.basis<int32_t>(a + 0x4f)};
    for(auto const &[row, other, rate] : turns) { for(size_t i{0}; i < 3; ++i) { basis[static_cast<size_t>(row)][i] = narrow32(int64_t{basis[static_cast<size_t>(row)][i]} + multiply17(rate, basis[static_cast<size_t>(other)][i])); } }
    basis = orthonormalise17(basis); e.set_basis(a + 0x4f, basis); basis3s short_basis;
    for(size_t j{0}; j < 3; ++j) { for(size_t i{0}; i < 3; ++i) { short_basis[j][i] = narrow16(basis[j][i] >> 3); } } e.set_basis(a + 0x13, short_basis);
  } else {
    auto basis{e.basis(a + 0x13)};
    for(auto const &[row, other, rate] : turns) { for(size_t i{0}; i < 3; ++i) { basis[static_cast<size_t>(row)][i] = narrow16(basis[static_cast<size_t>(row)][i] + (rate * basis[static_cast<size_t>(other)][i] >> 14)); } }
    e.set_basis(a + 0x13, orthonormalise14(basis));
  }
}

void display_aircraft(world_state &e, uint32_t const a, int16_t const milliseconds, bool const enabled) {
  e.set_basis(a + 0x31, e.basis(a + 0x13)); auto position{e.vector<int32_t>(a + 0x25)};
  if(enabled) {
    auto const velocity{e.vector(a + 0x9b)};
    for(size_t i{0}; i < 3; ++i) { position[i] = narrow32(int64_t{position[i]} + divide(narrow32(int64_t{velocity[i]} * milliseconds * 16), 1000)); }
  }
  e.set_vector(a + 0x43, position);
}

} // namespace flanker::simulation::detail
