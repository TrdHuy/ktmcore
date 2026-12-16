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
    std::size_t inflate_errors=0;
};
// The callback is synchronous. A null effect delegates an unhandled packet
// to the host. A non-null effect has already changed core state.
using Observe=std::function<void(const serialization::Frame&,const WorldEvent*)>;
struct Receiver {
    void disconnect(bool preserve_role);
    // Call after polling the role-selection link and processing its data.
    [[nodiscard]] bool maintain(std::int64_t role,bool waiting,bool draining,PulseTime,const Send&);
    World world;
    Pulse pulse;
    Release release{0,""};
    RoleGate gate;
    ServerSwitch route;
    Routes routes{};
    Context context;
    bool resumable=false;
    // Leave unset for a host that supplies already unwrapped frames. Raw mode
    // passes the output limit to the host zlib adapter before allocation.
    using Inflate=std::function<std::optional<serialization::Bytes>(std::span<const std::uint8_t>,std::size_t)>;
    Inflate inflate;
    static constexpr std::size_t inflate_limit=4194304;
    static bool zlib_header(std::span<const std::uint8_t> b) {
        return b.size()>2 && b[0]==0x78 && (b[0]*256+b[1])%31==0;
    }
    // One call per accepted read. Never substitute an empty body after failed
    // decompression, since a genuine empty switch packet returns home.
    [[nodiscard]] BatchResult batch(std::span<const serialization::Frame>,int expected,std::int64_t role,
                                    PulseTime,const serialization::Schema&,const Observe&);
};
} // namespace ktmcore::session
