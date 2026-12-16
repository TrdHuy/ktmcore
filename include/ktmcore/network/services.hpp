#pragma once

#include <ktmcore/network/requests.hpp>
#include <ktmcore/network/websocket.hpp>

namespace ktmcore::network {
// The session owner samples one active peer, then ends it before replacement.
// No process-global mutable state is shared across independent clients.
class TrafficTotals {
public:
    void observe(const Connection& peer);
    void observe(const WebSocketStream& peer);
    void end_session();
    [[nodiscard]] auto sent() const { return sent_ + active_sent_; }
    [[nodiscard]] auto received() const { return received_ + active_received_; }
private:
    std::uint64_t sent_ = 0, received_ = 0, active_sent_ = 0, active_received_ = 0;
};

enum class LoginStatus { accepted, malformed, expired, closing, outdated, blocked, full, failed };
[[nodiscard]] LoginStatus classify_login(std::string_view reply);
[[nodiscard]] std::int64_t wall_time_ms(std::int64_t unix_ms, int bias_minutes);

using Query = std::vector<std::pair<std::string,std::string>>;
struct HttpRequest {
    std::string url, header;
    double seconds;
    int redirects = 0;
};
struct HttpResponse {
    Outcome outcome;
    std::optional<int> status;
    serialization::Bytes body;
};
[[nodiscard]] HttpRequest read_request(std::string url, std::optional<Query> prepared = {}, double seconds = 10);
[[nodiscard]] HttpRequest post_request(std::string url, Content kind, double seconds = 10);
[[nodiscard]] HttpResponse http_response(bool accepted, Transfer result, int status, serialization::Bytes body);
} // namespace ktmcore::network
