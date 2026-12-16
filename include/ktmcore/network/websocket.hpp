#pragma once

#include <ktmcore/network/connection.hpp>
#include <string_view>

namespace ktmcore::network {
enum class Submit { ready, empty, overflow, unavailable };

// Host submits packets before poll, then consumes the returned batch once.
class WebSocketStream {
public:
    [[nodiscard]] bool configure(int game_port, std::string_view route);
    [[nodiscard]] bool open(int game_port, std::uint64_t now);
    [[nodiscard]] bool collect(std::span<const std::uint8_t> packet, bool invalid = false);
    [[nodiscard]] bool readable() const { return !batch_.empty(); }
    [[nodiscard]] bool draining() const { return state() != State::closed && terminal_ != CloseReason::none; }
    [[nodiscard]] serialization::Bytes read();
    [[nodiscard]] std::uint64_t received_size() const { return link_.received_size(); }
    [[nodiscard]] Submit begin_write(std::size_t size, std::size_t buffered);
    [[nodiscard]] bool complete_write(bool success, std::uint64_t wall_ms);
    [[nodiscard]] std::uint64_t sent_size() const { return sent_; }
    [[nodiscard]] std::uint64_t last_send() const { return last_send_; }
    void close(CloseReason cause = CloseReason::closed);
    [[nodiscard]] bool poll(std::uint64_t now, Peer peer);
    [[nodiscard]] State state() const { return link_.state(); }
    [[nodiscard]] CloseReason reason() const { return link_.reason(); }
    [[nodiscard]] auto deadline() const { return link_.deadline(); }

private:
    static constexpr std::size_t limit = 1048576;
    static constexpr std::size_t slice = 16384;
    static constexpr unsigned budget = 16;
    std::deque<serialization::Bytes> packets_;
    serialization::Bytes batch_;
    std::uint64_t sent_ = 0, last_send_ = 0;
    std::size_t writing_ = 0;
    std::size_t queued_ = 0, offset_ = 0;
    CloseReason terminal_ = CloseReason::none;
    bool close_after_read_ = false;
    int game_port_ = 0;
    Connection link_;
};
} // namespace ktmcore::network
