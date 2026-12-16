#pragma once
#include <ktmcore/session/world.hpp>
#include <ktmcore/session/ingest.hpp>
#include <ktmcore/session/servers.hpp>
#include <ktmcore/session/pulse.hpp>
#include <ktmcore/session/roles.hpp>

namespace ktmcore::session {
struct BatchResult {
    std::optional<serialization::Bytes> reply;
    bool stopped=false,blocked_switch=false;
};
// The callback is synchronous. A null effect delegates an unhandled packet
// to the host. A non-null effect has already changed core state.
using Observe=std::function<void(const serialization::Frame&,const WorldEvent*)>;
struct Receiver {
    World world;
    Pulse pulse;
    Release release{0,""};
    RoleGate gate;
    ServerSwitch route;
    Routes routes{};
    Context context;
    bool resumable=false;
    // One call per accepted read. Never substitute an empty body after failed
    // decompression, since a genuine empty switch packet returns home.
    [[nodiscard]] BatchResult batch(std::span<const serialization::Frame>,int expected,std::int64_t role,
                                    PulseTime,const serialization::Schema&,const Observe&);
};
} // namespace ktmcore::session
