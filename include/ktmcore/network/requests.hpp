#pragma once
#include <string_view>

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace ktmcore::network {
enum class Mode { get_data, binary, get, form, progress };
enum class Method { get, form, binary };
enum class EventKind { progress, done, timeout };
using RequestId = std::uint64_t;

struct Request {
    RequestId id;
    std::string path;
    RequestId owner;
    Method method;
};

struct Response {
    bool done;
    double progress;
};

struct RequestEvent {
    EventKind kind;
    RequestId id;
    RequestId listener;
    double progress;
    std::string path;
};

// Body, argument and result objects belong to the adapter. The scheduler
// correlates opaque handles and never stores credentials or executes callbacks.
class RequestQueue {
public:
    [[nodiscard]] bool enqueue(std::string path, Mode mode, RequestId listener,
                               double timeout, bool has_body);
    [[nodiscard]] std::vector<Request> dispatch(double now);
    [[nodiscard]] std::vector<RequestEvent> update(double now,
                                                   const std::map<RequestId, Response>& states);
private:
    struct Pending {
        std::string path;
        Mode mode;
        RequestId listener;
        double timeout;
        bool has_body;
    };
    struct Active {
        std::string path;
        double start, timeout;
        bool progress;
        std::vector<RequestId> listeners;
    };
    std::vector<Pending> pending_;
    std::map<std::string, RequestId> paths_;
    std::map<RequestId, Active> active_;
    RequestId serial_ = 0;
};

enum class Route { verify, sign_in, form, unknown };
enum class Content { binary, form, unknown };
enum class Transfer { complete, timeout, failed };
enum class Outcome { success, rejected, timeout, transport, http_error };
[[nodiscard]] int sdk_timeout(Route route, Content type);
[[nodiscard]] Outcome outcome(Transfer result, int status);

// Length-delimited UTF-8 data for the local fixture transport.
// The adapter owns JSON parsing and rejects non-object messages.
class LocalChannel {
public:
    [[nodiscard]] static std::string wrap(std::string_view utf8);
    [[nodiscard]] std::vector<std::string> consume(std::string_view chunk);
    [[nodiscard]] bool rejected() const { return rejected_; }
    void reject() { rejected_ = true; pending_.clear(); }
private:
    static constexpr std::size_t limit = 65536;
    std::string pending_;
    bool rejected_ = false;
};
} // namespace ktmcore::network
