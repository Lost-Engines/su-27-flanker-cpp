#pragma once
#include <functional>
#include "io/address_space.h"

namespace flanker::network {

struct session_packet {
  bytes payload;
  uint8_t recipient{255};
  bool reliable{false};
  bool operator==(session_packet const &) const = default;
};

// A message is a counted marker, an owner/object identifier, then class-specific
// fields. There is no message length; the handler consumes its own fields.
bool find_session_marker(binary_reader &input);
bytes session_message(uint32_t timestamp, uint16_t identifier, std::span<uint8_t const> body);

class session_outbox {
public:
  std::function<void(session_packet const &)> send;
  std::function<void()> service;
  void prepare(bool reliable);
  void append(bool reliable, uint32_t timestamp, uint16_t identifier, std::span<uint8_t const> body);
  void flush();
  bytes const &pending(bool reliable) const {
    return buffers[reliable ? 0 : 1];
  }
private:
  std::array<bytes, 2> buffers;
};

class session_clock {
public:
  explicit session_clock(address_space &state, uint32_t address = 0x482860)
    : e{state},
      a{address} {}
  std::function<void(session_packet const &)> send;
  std::function<uint32_t()> platform_time;
  std::function<void(uint32_t)> set_time;
  void initialise();
  void receive(uint32_t timestamp, uint32_t received_at);
  void broadcast();
  void request();
  void reply(uint8_t recipient);
  void accept(uint32_t remote_time);
private:
  address_space &e;
  uint32_t a;
  void send_clock(uint8_t command, uint8_t recipient);
};

} // namespace flanker::network
