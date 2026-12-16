#include <ktmcore/network/services.hpp>
#include <ktmcore/protocol/result_codes.hpp>
#include "../text.hpp"

namespace ktmcore::network {
void TrafficTotals::observe(const Connection& peer) {
    active_sent_ = peer.sent_size();
    active_received_ = peer.received_size();
}
void TrafficTotals::observe(const WebSocketStream& peer) {
    active_sent_ = peer.sent_size();
    active_received_ = peer.received_size();
}
void TrafficTotals::end_session() {
    sent_ += active_sent_;
    received_ += active_received_;
    active_sent_ = active_received_ = 0;
}

LoginStatus classify_login(std::string_view reply) {
    using protocol::Login;
    const auto code = parse_integer(reply);
    if (!code) return LoginStatus::malformed;
    switch (*code) {
    case static_cast<int>(Login::expired): return LoginStatus::expired;
    case static_cast<int>(Login::closing):
    case static_cast<int>(protocol::World::closing): return LoginStatus::closing;
    case static_cast<int>(Login::old_client): return LoginStatus::outdated;
    case -10: return LoginStatus::blocked;
    case static_cast<int>(Login::full): return LoginStatus::full;
    default: return *code < 0 ? LoginStatus::failed : LoginStatus::accepted;
    }
}

std::int64_t wall_time_ms(std::int64_t unix_ms, int bias_minutes) {
    const auto offset = std::int64_t{62135596800000} + std::int64_t{bias_minutes} * 60000;
    return static_cast<std::int64_t>(static_cast<std::uint64_t>(unix_ms) + static_cast<std::uint64_t>(offset));
}

HttpRequest read_request(std::string url, std::optional<Query> prepared, double seconds) {
    if (prepared) {
        url += '?';
        bool first = true;
        for (const auto& [key,value] : *prepared) {
            if (!first) url += '&';
            first = false;
            url += key + "=" + value;
        }
    }
    return {std::move(url),{},seconds};
}

HttpRequest post_request(std::string url, Content kind, double seconds) {
    std::string header;
    if (kind == Content::binary) header = "Content-Type: application/octet-stream";
    if (kind == Content::form) header = "Content-Type: application/x-www-form-urlencoded";
    return {std::move(url),std::move(header),seconds};
}

HttpResponse http_response(bool accepted, Transfer result, int status, serialization::Bytes body) {
    if (!accepted) return {Outcome::rejected,{},{}};
    const auto reason = outcome(result,status);
    if (reason == Outcome::success) return {reason,status,std::move(body)};
    if (reason == Outcome::http_error) return {reason,status,{}};
    return {reason,{},{}};
}
} // namespace ktmcore::network
