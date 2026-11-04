#include <chrono>
#include <iostream>
#include <thread>
#include "platform/network_peer.h"

int main() {
  using namespace flanker;
  try {
    auto const check{[](bool v,char const *m) { if(!v) { throw format_error{m}; } }};
    network_peer host{{true,{},10325,0,"127.0.0.1"}};
    network_peer client{{false,"127.0.0.1",host.port(),0,"127.0.0.1"}};
    auto const until{std::chrono::steady_clock::now()+std::chrono::seconds{5}};
    do { client.poll(); host.poll(); std::this_thread::sleep_for(std::chrono::milliseconds{1}); }
    while(!client.ready() && std::chrono::steady_clock::now()<until);
    check(client.ready(),"loopback peer discovery timed out"); host.poll();
    check(client.protocol().local_slot == 1,"wrong discovered slot");
    for(uint16_t i{0}; i<64; ++i) {
      network::datagram packet; packet.payload = {static_cast<uint8_t>(i),0,255,128};
      client.protocol().send(packet,0,true); host.poll(); client.poll();
      auto incoming{host.take_packets()}; check(incoming.size() == 1 && incoming[0].sender == 1 && incoming[0].payload == packet.payload,"loopback payload differs");
      check(client.protocol().peers[0].pending.packets.empty(),"reliable packet not acknowledged");
    }
    network_peer second{{false,"127.0.0.1",host.port(),0,"127.0.0.1"}};
    while(!second.ready() && std::chrono::steady_clock::now()<until) { second.poll(); host.poll(); client.poll(); }
    check(second.ready() && second.protocol().local_slot == 2,"second client was not assigned its own slot"); host.poll(); client.poll();
    network::datagram packet; packet.payload = {42,43,44}; host.protocol().send(packet,255,false); client.poll(); second.poll();
    check(client.take_packets().size() == 1 && second.take_packets().size() == 1,"broadcast missed a client");
    second.leave(); host.poll(); client.poll();
    check(!host.protocol().peers[2].active && !client.protocol().peers[2].active,"departed client remains present");
    host.leave(); client.poll(); check(!client.ready(),"client missed host departure");
    simulation::mission_network closed;
    { network_peer transient{{true,{},10325,0,"127.0.0.1"}}; closed = transient.mission_connection(); }
    closed.service(); closed.send({{},255,true});
    check(!closed.peer_active(0) && !closed.pending(0),"closed transport callbacks remain active");
    static_cast<void>(closed.milliseconds());
    std::cout << "IPv4 loopback: three peers, 64 reliable exchanges, broadcast and departures passed\n";
  } catch(std::exception const &e) { std::cerr << e.what() << '\n'; return 1; }
}
