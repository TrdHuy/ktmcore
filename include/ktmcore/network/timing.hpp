#pragma once

#include <ktmcore/serialization/bytes.hpp>
#include <optional>
#include <span>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>

namespace ktmcore::network {
enum class Sync { periodic, initial, server };

class Timing {
public:
    explicit Timing(std::int64_t offset = 0) : offset_(offset) {}
    [[nodiscard]] std::string clock_request(std::int64_t role, std::int64_t local_ms);
    void adjust(std::int64_t role, std::string_view reply, std::int64_t now_ticks, Sync mode);
    [[nodiscard]] std::int64_t verification_stamp(std::int64_t local_ms) const;
    [[nodiscard]] std::int64_t offset() const { return offset_; }
    void enter(std::int64_t now);
    void clear() { deadlines_.clear(); }
    void clear_waiting() { waiting_ = 0; }
    void remove(int command) { deadlines_.erase(command); }
    void restart(int command, std::int64_t now);
    [[nodiscard]] bool ready(int command, std::int64_t now) const;
    [[nodiscard]] bool due(int command, std::int64_t now);
    void sent(int command, std::int64_t now);
    void received(int command, std::int64_t now);
    [[nodiscard]] std::string sample(std::int64_t role, std::int64_t now, std::int64_t wall);
    [[nodiscard]] std::int64_t label(std::int64_t now) const;
    [[nodiscard]] bool expired(bool debug) const { return !debug && waiting_ > 10; }
    [[nodiscard]] std::int64_t waiting() const { return waiting_; }
    [[nodiscard]] std::int64_t samples() const { return samples_; }
    [[nodiscard]] std::int64_t half_trip() const { return half_trip_; }

private:
    std::int64_t offset_;
    std::map<int, std::int64_t> started_, deadlines_;
    std::int64_t half_trip_ = 0, displayed_ = -1, samples_ = 0, waiting_ = 0;
    std::int64_t previous_ = -1, wall_ = 0, ticks_ = 0;
};

class Heartbeat {
public:
    void reset();
    [[nodiscard]] std::int64_t token() const { return token_; }
    [[nodiscard]] serialization::Bytes packet(std::int64_t role,std::int64_t now) const;
    [[nodiscard]] std::optional<std::int64_t> sign_in(std::string_view reply);
    [[nodiscard]] serialization::Bytes due(std::int64_t role, std::int64_t now);
    void sync(std::int64_t role, std::span<const std::uint8_t> packet, std::int64_t now);
    [[nodiscard]] std::int64_t delta() const { return delta_; }

private:
    std::int64_t token_ = -1, last_ = -60000, delta_ = 0;
};
} // namespace ktmcore::network
