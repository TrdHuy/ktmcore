#include <ktmcore/network/timing.hpp>
#include "test_support.hpp"

namespace {
using namespace ktmcore::network;

void ping_lifecycle() {
    Timing timer;
    timer.enter(0);
    require(!timer.due(112,799) && timer.due(112,800), "position interval");
    require(!timer.due(23,9999) && timer.due(23,10000), "heartbeat interval");
    require(timer.sample(9,2000,5000) == "9:0:0", "first ping");
    for (int now=4000; now<=12000; now+=2000)
        require(timer.sample(9,now,now+3000).empty(), "overlapping ping");
    require(timer.waiting() == 6 && timer.label(11999) == -1 && timer.label(12000) == 9999,
            "outstanding ping label");
    timer.sent(112,12000);
    timer.received(112,12002);
    require(timer.half_trip() == 1 && timer.waiting() == 0 && timer.label(12002) == 9999,
            "other response preserves outstanding ping");
    require(timer.sample(9,14000,17030).empty(), "still pending");
    timer.received(613,14101);
    require(timer.label(14101) == 12101 && timer.samples() == 1, "elapsed ping");
    require(timer.sample(9,16000,19060) == "9:2000:2030", "two clock deltas");
    for (int now=18000; now<=38000; now+=2000) (void)timer.sample(9,now,now);
    require(timer.expired(false) && !timer.expired(true), "disconnect threshold");
    timer.clear();
    require(!timer.due(613,40000), "inactive timer");
}

void clock_synchronization() {
    Timing timer;
    timer.enter(0);
    for (int i = 1; i < 60; ++i) (void)timer.sample(9, i*2000, i*2000);
    require(timer.clock_request(9,234).empty(), "early clock request");
    (void)timer.sample(9,120000,120000);
    require(timer.clock_request(9,234) == "9:2340000" && timer.clock_request(9,235).empty(),
            "periodic sync once per sixty ticks");
    timer.adjust(9, "9:98000000:95000000", 100000000, Sync::periodic);
    require(timer.offset() == 4000000, "round trip adjustment");
    for (auto bad : {"9", "8:1:2", "9:abc:1", "9:1:abc", "9:1:2:invalid",
                     "9:99000000:1:1000000", "9:110000000:2", "9:9223372036854775808:1"})
        timer.adjust(9, bad, 100000000, Sync::periodic);
    require(timer.offset() == 4000000, "ignore stale or invalid replies");
    timer.adjust(9, "9:98000000:95000000", 100000000, Sync::server);
    require(timer.offset() == 5000000, "server accounted for transit");
    timer.adjust(9, "9:80000000:89000000", 100000000, Sync::initial);
    require(timer.offset() == 1000000, "no periodic cap on initial sync");
    require(timer.verification_stamp(63082281601234) == 1134, "SDK epoch and offset");
    Timing next{timer.offset()};
    require(next.offset() == timer.offset() && next.samples() == 0, "offset survives teardown");
}

void heartbeat_sync() {
    Heartbeat heart;
    require(!heart.sign_in("invalid") && heart.due(1, 0).empty(), "invalid token");
    require(heart.sign_in("-1") == -1 && heart.due(1,0).empty(), "rejected token");
    require(heart.sign_in("87") == 87 && heart.due(0,100).empty(), "invalid role");
    require(heart.due(9,100) == ktmcore::serialization::Bytes{8,9,16,87,32,192,132,61},
            "role, code and time");
    require(heart.due(9,60099).empty() && !heart.due(9,60100).empty(), "one minute interval");
    heart.sync(9, ktmcore::serialization::Bytes{8,8,24,110}, 100);
    require(heart.delta() == 0, "foreign role");
    heart.sync(9, ktmcore::serialization::Bytes{8,9,24,110}, 100);
    require(heart.delta() == 10, "offset in milliseconds");
    heart.reset();
    require(heart.delta() == 0 && heart.due(9,90000).empty(), "reset");
}
} // namespace

int main() {
    ping_lifecycle();
    clock_synchronization();
    heartbeat_sync();
}
