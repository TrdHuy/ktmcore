#include <ktmcore/network/connection.hpp>
#include "test_support.hpp"

namespace {
using namespace ktmcore::network;
using ktmcore::serialization::Bytes;

void first_byte_deadline() {
    Connection link;
    require(!link.open(0,0) && !link.open(65536,0), "port limits");
    require(link.open(12345, 100) && !link.open(12345, 101), "single-use link");
    require(link.poll(15099, Peer::connected, false), "before deadline");
    require(!link.poll(15100, Peer::connected, false), "silent peer");
    link.close();
    require(link.reason() == CloseReason::connect && !link.open(12345, 20000), "sticky cause");
    Connection active;
    require(active.open(12345, 100) && active.poll(15100, Peer::connected, true), "partial first byte");
    require(active.poll(99999, Peer::connected, false), "deadline not cancelled");
    require(!active.poll(100000, Peer::closed, false) && active.reason() == CloseReason::eof,
            "partner ended stream");
    Connection pending;
    require(pending.open(42,0) && pending.poll(1, Peer::connecting, false), "pending handshake");
    require(!pending.poll(2, Peer::closed, false) && pending.reason() == CloseReason::connect,
            "handshake rejection");
}

void partial_sends() {
    Connection link;
    Bytes first{1,2,3};
    require(!link.submit(first, 1), "send before open");
    require(link.open(42, 1) && link.poll(2, Peer::connected, false), "open");
    require(!link.submit({}, 2), "empty send");
    require(link.submit(first, 3) && link.sent_size() == 3, "count submitted bytes once");
    first[0] = 0;
    require(link.pending()[0] == 1 && link.complete(1) && link.last_send() == 3, "short write");
    require(link.submit(Bytes{4,5}, 4) && link.last_send() == 4, "queued send");
    require(link.complete(0) && link.pending().size() == 2 && link.pending()[0] == 2, "stall");
    require(link.complete(2) && link.pending()[0] == 4 && link.sent_size() == 5, "resume in order");
    require(link.complete(2) && link.pending().empty(), "fully drained");
    link.received(2);
    require(link.received_size() == 2 && link.poll(20000, Peer::connected, false), "first read");
    require(link.submit(first, 9) && !link.complete(std::nullopt), "send failure");
    require(link.reason() == CloseReason::send && link.sent_size() == 8 && link.last_send() == 4,
            "failed send counted but not timestamped");
    require(link.pending().empty(), "close clears pending queue");
}

void observable_deadline() {
    Connection link;
    require(!link.deadline() && link.open(42, 7) && link.deadline() == 15007, "deadline published");
    require(link.poll(8, Peer::connected, true) && !link.deadline(), "deadline after first byte");
    link.close(CloseReason::timeout);
    require(link.reason() == CloseReason::timeout, "caller-defined timeout");
}
} // namespace

int main() {
    first_byte_deadline();
    partial_sends();
    observable_deadline();
}
