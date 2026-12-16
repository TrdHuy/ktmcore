#pragma once

#include <ktmcore/serialization/bytes.hpp>
#include <optional>
#include <functional>
#include <deque>
#include <span>

namespace ktmcore::network {
enum class State { fresh, opening, open, closed };
enum class Peer { connecting, connected, closed };
enum class CloseReason { none, closed, connect, eof, receive, send, timeout };

// The platform owns the peer. The common coordinator submits observations,
// performs IO and applies returned data. A closed link cannot be reused.
class Connection {
public:
    // A short write, including zero, yields until the next host poll.
    // A missing result signals a failed write.
    using Put=std::function<std::optional<std::size_t>(std::span<const std::uint8_t>)>;
    [[nodiscard]] bool open(int port, std::uint64_t now);
    [[nodiscard]] bool open(int port, std::uint64_t now, bool accepted);
    [[nodiscard]] bool send(std::span<const std::uint8_t> bytes,std::uint64_t wall_ms,const Put&);
    [[nodiscard]] bool poll(std::uint64_t now,Peer peer,bool readable,const Put&);
    [[nodiscard]] bool poll(std::uint64_t now, Peer peer, bool readable);
    void close(CloseReason reason = CloseReason::closed);
    [[nodiscard]] State state() const { return state_; }
    [[nodiscard]] CloseReason reason() const { return reason_; }
    [[nodiscard]] std::optional<std::uint64_t> deadline() const {
        if (!started_) return std::nullopt;
        return *started_ + 15000;
    }


    [[nodiscard]] bool submit(std::span<const std::uint8_t> bytes, std::uint64_t wall_ms);
    [[nodiscard]] std::span<const std::uint8_t> pending() const;
    [[nodiscard]] bool complete(std::optional<std::size_t> written);
    void received(std::size_t size);
    [[nodiscard]] std::uint64_t sent_size() const { return sent_; }
    [[nodiscard]] std::uint64_t received_size() const { return received_; }
    [[nodiscard]] std::uint64_t last_send() const { return last_send_; }

private:
    std::deque<serialization::Bytes> queue_;
    std::size_t offset_ = 0;
    std::optional<std::uint64_t> send_time_;
    std::uint64_t sent_ = 0, received_ = 0, last_send_ = 0;
    State state_ = State::fresh;
    CloseReason reason_ = CloseReason::none;
    std::optional<std::uint64_t> started_;
};
} // namespace ktmcore::network
