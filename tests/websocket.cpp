#include <ktmcore/network/websocket.hpp>
#include "test_support.hpp"

namespace {
using namespace ktmcore::network;
using ktmcore::serialization::Bytes;

void validate_route() {
    WebSocketStream stream;
    for (auto invalid : {"", "http://127.0.0.1:42", "ws://localhost:42", "ws://127.0.0.1:0",
                         "ws://127.0.0.1:0042", "wss://127.0.0.1:65536", "ws://127.0.0.1:1@a/"})
        require(!stream.configure(42, invalid), "gateway origin rejected");
    require(stream.configure(42, "wss://127.0.0.1:65535/path"), "secure QA route");
    require(!stream.configure(42, "ws://127.0.0.1:1/"), "single route");
    require(!stream.open(43, 1) && stream.open(42, 1) && !stream.open(42, 1), "single-use port");
    require(stream.poll(15000, Peer::connecting) && !stream.poll(15001, Peer::connecting), "deadline");
    require(stream.reason() == CloseReason::connect, "timeout reason");
}

WebSocketStream fresh_stream() {
    WebSocketStream stream;
    require(stream.configure(100, "ws://127.0.0.1:1/") && stream.open(100, 0), "routing");
    require(stream.poll(1, Peer::connected), "open");
    return stream;
}

void drain_before_eof() {
    auto link = fresh_stream();
    Bytes data(16 * 16384 + 5, 42);
    require(link.collect(data), "accept binary packet");
    require(link.poll(15000, Peer::closed) && link.draining(), "pending final bytes");
    require(link.poll(15001, Peer::closed), "repeat poll preserves unread data");
    require(link.read() == Bytes(16 * 16384, 42), "budget of sixteen slices");
    require(link.poll(15002, Peer::closed) && link.read() == Bytes(5,42), "final short read");
    require(link.reason() == CloseReason::eof && link.state() == State::closed, "EOF after read");
    require(link.received_size() == data.size() && link.read().empty(), "count bytes once");
    auto exact = fresh_stream();
    for (unsigned i = 0; i < 16; ++i) require(exact.collect(Bytes{1}), "one-byte message");
    require(exact.poll(2,Peer::closed) && exact.read() == Bytes(16,1), "16 messages");
    require(exact.draining() && !exact.poll(3,Peer::closed), "EOF waits for next budget");
}

void bounded_receive() {
    auto link = fresh_stream();
    require(link.collect({}) && link.collect(Bytes{7}), "empty packet ignored");
    require(!link.collect(Bytes{9}, true), "text excluded");
    require(link.poll(2,Peer::closed) && link.read() == Bytes{7}, "deliver valid prefix");
    require(link.reason() == CloseReason::receive, "receive failure takes precedence over EOF");
    auto full = fresh_stream();
    require(full.collect(Bytes(1048576)), "buffer at limit");
    require(!full.collect(Bytes{1}), "receive overflow");
    require(full.draining(), "queued data retained while draining");
    full.close();
    require(full.read().empty() && full.reason() == CloseReason::receive, "cancel while draining");
}

void bounded_send() {
    auto link = fresh_stream();
    require(link.begin_write(0,0) == Submit::empty, "empty packet");
    require(link.begin_write(1,1048575) == Submit::ready && link.complete_write(true,42),
            "fits write capacity");
    require(link.sent_size() == 1 && link.last_send() == 42, "count successful datagrams");
    require(link.begin_write(1,1048576) == Submit::overflow && link.reason() == CloseReason::send,
            "write overflow");
    auto failed = fresh_stream();
    require(failed.begin_write(10,0) == Submit::ready && !failed.complete_write(false,55),
            "failed put");
    require(failed.sent_size() == 0 && failed.last_send() == 0, "no failed datagram accounting");
    auto draining = fresh_stream();
    require(draining.collect(Bytes{1}) && draining.poll(1,Peer::closed), "unread final byte");
    require(draining.begin_write(1,0) == Submit::unavailable, "no writes while draining");
}
} // namespace

int main() {
    validate_route();
    drain_before_eof();
    bounded_receive();
    bounded_send();
}
