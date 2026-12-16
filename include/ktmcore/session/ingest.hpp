#pragma once

#include <ktmcore/serialization/framing.hpp>
#include <optional>

namespace ktmcore::session {
struct Commands {
    std::int32_t enter, sync, play, inventory, switch_server, heartbeat, clock, ping, release;
};
enum class Target { ignore, stop, switch_server, release, reply, inventory, gameplay };
enum class Timing { none, received, clear };
struct Context {
    bool active = false;
    bool pending = false;
    bool transfer = false;
    bool failed = false;
};
struct Decision {
    Target target = Target::ignore;
    Timing timing = Timing::none;
    bool acknowledge = false;
};

// Construct per transport read, after Channel filtering. Apply the decision
// before asking about the next frame so a switch can stop the current batch.
class Ingest {
public:
    Ingest(Commands commands, std::int32_t expected, std::int64_t role);
    [[nodiscard]] Decision route(const serialization::Frame& frame, Context state);
    [[nodiscard]] const auto& reply() const { return reply_; }
private:
    Commands codes_;
    std::int32_t expected_;
    serialization::Bytes role_;
    std::optional<serialization::Bytes> reply_;
};

// One watchdog per request, spanning all transport reads.
class ReplyWatch {
public:
    ReplyWatch(std::uint64_t now, bool waiting_for_transport) {
        if (!waiting_for_transport) start_ = now;
    }
    void received(std::uint64_t now) { if (!start_) start_ = now; }
    [[nodiscard]] bool expired(std::uint64_t now) const {
        return start_ && now >= *start_ && now - *start_ >= 12000;
    }
private:
    std::optional<std::uint64_t> start_;
};
} // namespace ktmcore::session
