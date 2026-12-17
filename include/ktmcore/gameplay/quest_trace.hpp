#pragma once
#include <ktmcore/gameplay/targeting.hpp>

namespace ktmcore::gameplay {
class QuestTrace {
public:
    ActorId player{};
    // The host supplies a UTC timestamp with millisecond precision when a
    // trace is emitted. Expiry and suppression use the monotonic clock.
    std::function<std::string()> utc_stamp;
    std::function<void(const std::string&)> sink;
    void configure(std::string_view search);
    std::string follow(int id, int map, Position hero, std::int64_t now);
    int watching(int map, std::int64_t now) const;
    // The traced character from configure, or 0 when tracing is off.
    int role() const { return role_; }
    std::string position_line(std::string_view stage, int id, int map, Position hero, std::int64_t now);
    std::string destination(int code, int map, Position point, std::int64_t now);
    std::string spawn(std::string_view stage, const Monster& row, int map, std::int64_t now);
    std::string target(int id, int map, ActorId selected, const Population& data, std::int64_t now);

private:
    int role_{}, task_ = 258, zone_ = 59, resource_ = 2057;
    std::int64_t expiry_{}, last_target_ = -1;
    bool initialized_{};
    std::string log_line(const std::string& message) const;
};
} // namespace ktmcore::gameplay
