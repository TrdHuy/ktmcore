#pragma once

#include <ktmcore/protocol/trade.hpp>

namespace ktmcore::session {
struct Destination {
    std::int32_t map, x, y;
    bool restore;
};
struct Leave {
    bool clear_stalls;
    bool dismiss;
};
class Conversion {
public:
    [[nodiscard]] std::optional<Destination> target(std::string_view payload, std::int64_t role, bool has_character);
    // The host calls leave on play confirmation and drains cancellation once before entry.
    [[nodiscard]] Leave leave(std::int64_t role, protocol::Trade& trade, std::int64_t team);
    [[nodiscard]] std::optional<std::string> cancel();
    void reset() { waiting_ = false; }
    [[nodiscard]] bool waiting() const { return waiting_; }
private:
    bool waiting_ = false;
    std::optional<std::string> cancellation_;
};
} // namespace ktmcore::session
