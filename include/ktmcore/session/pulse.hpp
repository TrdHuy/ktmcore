#pragma once
#include <ktmcore/network/timing.hpp>
#include <functional>
namespace ktmcore::session {
struct PulseTime { std::int64_t frame_ms,wall_ms,protocol_ms; };
struct Report {
    std::int64_t role,map,x,y;
    std::vector<std::int64_t> peers;
    bool active,transfer;
};
enum class ReportResult { ok,send_failed,expired };
// The host consumes the payload synchronously, framing and sending exactly once.
using Send=std::function<bool(int,std::span<const std::uint8_t>)>;
struct Pulse {
    network::Heartbeat heart;
    network::Timing timing;
    [[nodiscard]] bool heartbeat(const Report&,PulseTime,const Send&);
    [[nodiscard]] ReportResult position(const Report&,PulseTime,bool debug,const Send&);
};
} // namespace ktmcore::session
