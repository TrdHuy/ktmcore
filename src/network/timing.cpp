#include <ktmcore/network/timing.hpp>
#include <ktmcore/serialization/message.hpp>

#include <charconv>
#include <optional>

namespace ktmcore::network {
namespace {
constexpr int ping = 613;
constexpr int heartbeat = 23;
constexpr int position = 112;

bool timed_command(int command) {
    return command == heartbeat || command == 107 || command == position || command == 114;
}
} // namespace

void Timing::enter(std::int64_t now) {
    for (int command : {heartbeat, position, ping}) restart(command, now);
    waiting_ = 0;
}

void Timing::restart(int command, std::int64_t now) {
    switch (command) {
    case heartbeat: deadlines_[command] = now + 10000; break;
    case position: deadlines_[command] = now + 800; break;
    case ping: deadlines_[command] = now + 2000; break;
    }
}

bool Timing::ready(int command, std::int64_t now) const {
    auto it = deadlines_.find(command);
    return it != deadlines_.end() && now >= it->second;
}

bool Timing::due(int command, std::int64_t now) {
    if (!ready(command, now)) return false;
    restart(command, now);
    return true;
}

void Timing::sent(int command, std::int64_t now) {
    if (command == ping || timed_command(command)) started_[command] = now;
}

void Timing::received(int command, std::int64_t now) {
    waiting_ = 0;
    if (command == ping) {
        ++samples_;
        displayed_ = now - started_[ping];
        if (displayed_ <= 0) displayed_ = 20;
        started_.erase(ping);
    } else if (timed_command(command)) {
        const auto start = started_.find(command);
        half_trip_ = (now - (start == started_.end() ? 0 : start->second)) / 2;
    }
}

std::string Timing::sample(std::int64_t role, std::int64_t now, std::int64_t wall) {
    if (!due(ping, now)) return {};
    const auto elapsed = previous_ < 0 ? 0 : now - previous_;
    const auto wall_delta = previous_ < 0 ? 0 : wall - wall_;
    previous_ = now;
    wall_ = wall;
    ++waiting_;
    ++ticks_;
    if (started_.contains(ping)) return {};
    sent(ping, now);
    return std::to_string(role) + ":" + std::to_string(elapsed) + ":" + std::to_string(wall_delta);
}

std::int64_t Timing::label(std::int64_t now) const {
    const auto it = started_.find(ping);
    return it != started_.end() && now - it->second >= 10000 ? 9999 : displayed_;
}

namespace {
std::optional<std::int64_t> parse_integer(std::string_view text) {
    if (text.starts_with('+')) {
        text.remove_prefix(1);
        if (text.starts_with('-')) return std::nullopt;
    }
    if (text.empty()) return std::nullopt;
    std::int64_t value;
    const auto end = text.data() + text.size();
    auto result = std::from_chars(text.data(), end, value);
    if (result.ec != std::errc{} || result.ptr != end) return std::nullopt;
    return value;
}

// Match the 64-bit wrapping clock arithmetic of the scripting runtime.
std::int64_t difference(std::int64_t a, std::int64_t b) {
    return static_cast<std::int64_t>(static_cast<std::uint64_t>(a) - static_cast<std::uint64_t>(b));
}

std::int64_t to_ticks(std::int64_t ms) {
    return static_cast<std::int64_t>(static_cast<std::uint64_t>(ms) * 10000);
}
} // namespace

std::string Timing::clock_request(std::int64_t role, std::int64_t local_ms) {
    if (ticks_ < 60) return {};
    ticks_ = 0;
    return std::to_string(role) + ":" + std::to_string(to_ticks(local_ms));
}

void Timing::adjust(std::int64_t role, std::string_view reply, std::int64_t now_ticks, Sync mode) {
    std::int64_t fields[4]{0,0,0,6000000};
    const int max_count = mode == Sync::periodic ? 4 : 3;
    for (int i = 0; i < max_count; ++i) {
        const auto separator = reply.find(':');
        auto value = parse_integer(reply.substr(0, separator));
        if (!value) return;
        fields[i] = *value;
        if (separator == std::string_view::npos) {
            if (i < 2) return;
            break;
        }
        reply.remove_prefix(separator + 1);
    }
    if (fields[0] != role) return;
    const auto elapsed = difference(now_ticks, fields[1]);
    if (mode == Sync::periodic && (elapsed < 0 || elapsed >= fields[3])) return;
    const auto transit = mode == Sync::server ? 0 : elapsed / 2;
    offset_ = difference(difference(now_ticks, fields[2]), transit);
}

std::int64_t Timing::verification_stamp(std::int64_t local_ms) const {
    return difference(to_ticks(difference(local_ms, 63082281600000)), offset_) / 10000;
}

namespace {
const serialization::Schema heart_schema{{"heart", {{"int","int","long","long"}, {}}}};
}

void Heartbeat::reset() {
    token_ = -1;
    last_ = -60000;
    delta_ = 0;
}

std::optional<std::int64_t> Heartbeat::sign_in(std::string_view reply) {
    reset();
    auto value = parse_integer(reply);
    if (value && *value >= 0) token_ = *value;
    return value;
}

serialization::Bytes Heartbeat::due(std::int64_t role, std::int64_t now) {
    if (token_ < 0 || role <= 0 || difference(now, last_) < 60000) return {};
    last_ = now;
    using serialization::Value;
    auto data = serialization::encode_message(heart_schema, "heart",
        {{1, Value{role}}, {2, Value{token_}}, {4, Value{to_ticks(now)}}});
    return data ? std::move(*data) : serialization::Bytes{};
}

void Heartbeat::sync(std::int64_t role, std::span<const std::uint8_t> packet, std::int64_t now) {
    auto reply = serialization::decode_message(heart_schema, "heart", packet, {1,3});
    if (!reply || std::get<std::int64_t>((*reply)[0].second.data) != role) return;
    delta_ = difference(std::get<std::int64_t>((*reply)[2].second.data), now);
}
} // namespace ktmcore::network
