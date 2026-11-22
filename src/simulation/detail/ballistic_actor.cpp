#include "ballistic_actor.h"
#include "math/attitude.h"
#include "simulation/detail/aircraft.h"

namespace flanker::simulation::detail {

void ballistic_actor::prepare(uint32_t const definition, uint8_t const flags, uint16_t const interval) {
  construct_actor(e, a, static_cast<uint32_t>(e.get<int16_t>(definition + 45)), true);
  e.put<uint32_t>(a, 0x45ebb0);
  e.put<uint32_t>(a + 0xb6, definition);
  e.put<uint8_t>(a + 0xa1, 255);
  e.put<uint16_t>(a + 0xba, interval);
  e.put<uint8_t>(a + 0xbc, flags);
  for(uint32_t j{0}; j < 3; ++j) {
    e.put<uint8_t>(a + 0xbd + j, 1);
  }
}

void ballistic_actor::finish_pose() {
  auto const velocity{e.vector(a + 0x95)};
  uint32_t square{0};
  for(uint32_t j{0}; j < 3; ++j) {
    square += static_cast<uint32_t>(velocity[j] * velocity[j]);
    e.put(a + 0xaa + j * 4, velocity[j] * 16384);
  }
  e.put(a + 0x91, narrow16(integer_sqrt(square)));
  auto const basis{e.basis(a + 0x13)};
  auto const position{e.vector<int32_t>(a + 0x25)};
  basis3i fine;
  for(size_t i{0}; i < 3; ++i) {
    for(size_t j{0}; j < 3; ++j) {
      fine[i][j] = basis[i][j] * 8;
    }
  }
  e.set_basis(a + 0x4f, fine);
  auto precise{position};
  for(auto &v : precise) {
    v = shift_left(v, 3);
  }
  e.set_vector(a + 0x73, precise);
  e.set_basis(a + 0x31, basis);
  e.set_vector(a + 0x43, position);
}

void ballistic_actor::aircraft_launch(uint32_t const parent, vector3s const &offset, uint32_t const definition) {
  prepare(definition, 14, 2);
  e.put<uint16_t>(a + 0xc0, e.get<uint16_t>(parent + 0x10));
  e.put(a + 0xa6, (e.get<uint32_t>(definition + 1) & 0x300) ? 144 : 80);
  auto const basis{e.basis(parent + 0x13)};
  e.set_basis(a + 0x13, basis);
  auto position{e.vector<int32_t>(parent + 0x25)};
  for(size_t i{0}; i < 3; ++i) {
    int64_t sum{0};
    for(size_t j{0}; j < 3; ++j) {
      sum += int64_t{basis[j][i]} * offset[j];
    }
    position[i] = narrow32(int64_t{position[i]} + narrow16(narrow32(sum) >> 14));
  }
  e.set_vector(a + 0x25, position);
  auto velocity{e.vector(parent + 0x95)};
  auto const speed{e.get<int16_t>(definition + 47)};
  for(size_t j{0}; j < 3; ++j) {
    velocity[j] = narrow16(velocity[j] + (basis[0][j] * speed >> 14));
  }
  e.set_vector(a + 0x95, velocity);
  if(parent == 0x481d50) {
    e.put<uint8_t>(a + 0xbc, 15);
  }
  finish_pose();
}

void ballistic_actor::surface_launch(vector3s const &direction, vector3i const &position, uint32_t const definition, uint32_t const parent, int32_t const lifetime) {
  prepare(definition, e.get<uint32_t>(0x4643f8) == 0x30314d46 ? 4 : 5, 1);
  e.put(a + 0xa6, lifetime);
  e.put<uint16_t>(a + 0xc0, parent ? e.get<uint16_t>(parent + 0x10) : 0);
  basis3s basis{direction, !direction[0] && !direction[2] ? vector3s{0, 0, 16384} : vector3s{0, 16384, 0}, {}};
  basis = orthonormalise14(basis);
  e.set_basis(a + 0x13, basis);
  e.set_vector(a + 0x25, position);
  auto velocity{basis[0]};
  auto const speed{e.get<int16_t>(definition + 47)};
  for(auto &v : velocity) {
    v = narrow16(v * speed >> 14);
  }
  e.set_vector(a + 0x95, velocity);
  finish_pose();
}

int32_t ballistic_actor::tick() {
  if(!(e.get<uint32_t>(a + 0x87) & 0x8000)) {
    return 1;
  }
  vector3s velocity;
  for(uint32_t j{0}; j < 3; ++j) {
    velocity[j] = narrow16(e.get(a + 0xaa + j * 4) >> 14);
  }
  e.set_vector(a + 0x95, velocity);
  e.put(a + 0xae, int64_t{e.get(a + 0xae)} - 20090);
  e.put(a + 0x91, approximate_distance({velocity[0], velocity[1], velocity[2]}));
  e.put<int16_t>(a + 0xba, e.get<int16_t>(a + 0xba) - 1);
  if(e.get<int16_t>(a + 0xba) < 1) {
    if(auto const contact{collision()}) {
      explosion(e.get<uint32_t>(a + 0xb6) + 39, contact == 4 ? e.get<uint32_t>(0x47e988) : 0);
      return 1;
    }
  }
  e.put(a + 0xa6, int64_t{e.get(a + 0xa6)} - 1);
  if(e.get(a + 0xa6) <= 0) {
    explosion(e.get<uint32_t>(a + 0xb6) + 39, 0);
    return 1;
  }
  return 0;
}

} // namespace flanker::simulation::detail
