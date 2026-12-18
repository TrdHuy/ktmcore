#include <ktmcore/network/websocket.hpp>

#include <algorithm>
#include <charconv>
#include <utility>

namespace ktmcore::network {
bool WebSocketStream::configure(int game_port, std::string_view route) {
    if (game_port_ || state() != State::fresh || game_port <= 0 || game_port > 65535) return false;
    if (route.starts_with("ws://")) route.remove_prefix(5);
    else if (route.starts_with("wss://")) route.remove_prefix(6);
    else return false;
    constexpr std::string_view host = "127.0.0.1:";
    if (!route.starts_with(host)) return false;
    route.remove_prefix(host.size());
    const auto port = route.substr(0, route.find('/'));
    if (port.empty() || port.front() == '0') return false;
    std::uint16_t gateway = 0;
    auto end = port.data() + port.size();
    auto result = std::from_chars(port.data(), end, gateway);
    if (result.ec != std::errc{} || result.ptr != end || !gateway) return false;
    game_port_ = game_port;
    return true;
}

bool WebSocketStream::open(int game_port, std::uint64_t now) {
    return game_port_ != 0 && game_port_ == game_port && link_.open(game_port, now);
}

bool WebSocketStream::collect(std::span<const std::uint8_t> packet, bool invalid) {
    if (draining() || state() == State::closed || state() == State::fresh) return false;
    if (invalid || packet.size() > limit - queued_) {
        terminal_ = CloseReason::receive;
        return false;
    }
    if (!packet.empty()) {
        packets_.emplace_back(packet.begin(), packet.end());
        queued_ += packet.size();
    }
    return true;
}

bool WebSocketStream::poll(std::uint64_t now, Peer peer) {
    if (state() == State::closed || state() == State::fresh) return false;
    if (peer == Peer::closed && !draining())
        terminal_ = state() == State::opening ? CloseReason::connect : CloseReason::eof;
    // A terminal read must preserve the observed handshake state. Otherwise
    // a failed connection with queued data can appear to have opened.
    const Peer observed = state() == State::open || peer == Peer::connected
        ? Peer::connected : Peer::connecting;
    if (!batch_.empty()) return link_.poll(now, observed, true);
    unsigned slices = 0;
    while (slices < budget && !packets_.empty()) {
        const auto& packet = packets_.front();
        const auto count = std::min(slice, packet.size() - offset_);
        const auto part = std::span(packet).subspan(offset_, count);
        batch_.insert(batch_.end(), part.begin(), part.end());
        queued_ -= count;
        offset_ += count;
        if (offset_ == packet.size()) {
            packets_.pop_front();
            offset_ = 0;
        }
        ++slices;
    }
    // A terminal zero-byte read consumes a slice of its own.
    close_after_read_ = draining() && slices < budget;
    if (batch_.empty() && close_after_read_) {
        close();
        return false;
    }
    link_.received(batch_.size());
    if (!link_.poll(now, observed, !batch_.empty())) {
        close();
        return false;
    }
    return true;
}

serialization::Bytes WebSocketStream::read() {
    auto result = std::exchange(batch_, {});
    if (close_after_read_) close();
    return result;
}

Submit WebSocketStream::begin_write(std::size_t size, std::size_t buffered) {
    if (state() != State::open || draining() || writing_) return Submit::unavailable;
    if (!size) return Submit::empty;
    if (buffered > limit || size > limit - buffered) {
        close(CloseReason::send);
        return Submit::overflow;
    }
    writing_ = size;
    return Submit::ready;
}

bool WebSocketStream::complete_write(bool success, std::uint64_t wall_ms) {
    if (!writing_) return false;
    if (!success) {
        close(CloseReason::send);
        return false;
    }
    sent_ += writing_;
    writing_ = 0;
    last_send_ = wall_ms;
    return true;
}

void WebSocketStream::close(CloseReason cause) {
    link_.close(draining() ? terminal_ : cause);
    packets_.clear();
    batch_.clear();
    writing_ = queued_ = offset_ = 0;
    close_after_read_ = false;
}
} // namespace ktmcore::network
