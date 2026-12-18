#include <ktmcore/network/requests.hpp>
#include "test_support.hpp"

int main() {
    using namespace ktmcore::network;
    RequestQueue queue;
    require(!queue.enqueue("", Mode::get, 0, 0, false), "empty URL");
    require(queue.enqueue("a", Mode::progress, 10, 3, false) &&
            queue.enqueue("a", Mode::progress, 11, 9, false) &&
            queue.enqueue("a", Mode::binary, 12, 1, true) &&
            queue.enqueue("b", Mode::get_data, 13, 1, false), "queue");
    auto batch = queue.dispatch(10);
    require(batch.size() == 2 && batch[0].method == Method::get && batch[0].owner == 10,
            "first request owns method");
    auto events = queue.update(13, {{1,{false,0.25}}});
    require(events.size() == 1 && events[0].listener == 10 && events[0].progress == 0.25,
            "progress only for first listener");
    events = queue.update(14, {{1,{true,1.0}}});
    require(events.size() == 3 && events[0].kind == EventKind::done && events[2].listener == 12,
            "completion before timeout");
    require(queue.update(40, {}).empty(), "timeout is strict");
    events = queue.update(40.01, {});
    require(events.size() == 1 && events[0].kind == EventKind::timeout && events[0].path == "b",
            "get data resets timeout");
    require(queue.enqueue("a", Mode::binary, 14, 1, true) &&
            queue.enqueue("b", Mode::form, 15, 2, true) &&
            queue.enqueue("c", Mode::get, 16, 2, false), "reusable path");
    batch = queue.dispatch(50);
    require(batch[0].id == 3 && batch[0].method == Method::binary && batch[1].method == Method::form,
            "post request types");
    require(queue.enqueue("c", Mode::progress, 17, 0, false) && queue.dispatch(51).empty(),
            "late subscriber");
    require(queue.update(52, {}).empty() && queue.update(53, {}).size() == 3 &&
            queue.update(81, {}).size() == 1, "binary resets timeout");
    require(sdk_timeout(Route::verify, Content::binary) == 10 &&
            sdk_timeout(Route::sign_in, Content::form) == 0 &&
            sdk_timeout(Route::form, Content::form) == 12 &&
            sdk_timeout(Route::verify, Content::form) == -1, "request modes and limits");
    require(outcome(Transfer::timeout, 200) == Outcome::timeout &&
            outcome(Transfer::failed, 403) == Outcome::transport &&
            outcome(Transfer::complete, 199) == Outcome::http_error &&
            outcome(Transfer::complete, 299) == Outcome::success &&
            outcome(Transfer::complete, 300) == Outcome::http_error, "response classification");

    LocalChannel channel;
    const auto first = LocalChannel::wrap("{}");
    const auto second = LocalChannel::wrap("{\"code\":2}");
    require(first == std::string("\x02\0\0\0{}",6), "length prefix");
    require(channel.consume(first.substr(0,3)).empty(), "partial prefix");
    require(channel.consume(first.substr(3) + second) == std::vector<std::string>{"{}", "{\"code\":2}"},
            "coalesced messages");
    require(channel.consume(first + std::string(4,0)).empty() && channel.rejected(), "reject full batch");
    require(channel.consume(first).empty() && LocalChannel::wrap(std::string(65537,'x')).empty(),
            "sticky rejection and send limit");
}
