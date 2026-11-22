#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace flanker::network {

class duplicate_window {
public:
  // Original 1..1023 sequence space; zero is accepted on input, but never sent.
  // Values beyond the window are rejected instead of indexing past the peer.
  bool observe(uint16_t sequence);
  std::array<uint32_t, 32> words{};
};

struct pending_packet {
  uint16_t sequence{0};
  uint32_t sent_at{0};
  uint32_t retries{0};
};
struct retry_batch {
  std::vector<uint16_t> sequences;
  std::optional<uint16_t> failed_sequence;
};

class pending_packets {
public:
  void add(uint16_t sequence, uint32_t now);
  // Retains the original non-head acknowledgement bug; see validation notes.
  bool acknowledge(uint16_t sequence);
  retry_batch retry(uint32_t now);
  std::vector<pending_packet> packets;                                         // Newest first, matching the native chain.
};

} // namespace flanker::network
