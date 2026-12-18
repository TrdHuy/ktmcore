#include <ktmcore/network/connection.hpp>

namespace ktmcore::network {
bool Connection::open(int port, std::uint64_t now) {
    if (state_ != State::fresh || port < 1 || port > 65535) return false;
    state_ = State::opening;
    started_ = now;
    return true;
}

bool Connection::poll(std::uint64_t now, Peer peer, bool readable) {
    if (state_ != State::opening && state_ != State::open) return false;
    if (peer == Peer::connected) {
        state_ = State::open;
        if (readable) started_.reset();
    } else if (state_ == State::open || peer == Peer::closed) {
        close(state_ == State::opening ? CloseReason::connect : CloseReason::eof);
        return false;
    }
    if (started_ && now >= *started_ && now - *started_ >= 15000) {
        close(CloseReason::connect);
        return false;
    }
    return true;
}

bool Connection::open(int port,std::uint64_t now,bool accepted) {
    if (!open(port,now)) return false;
    if (!accepted) close(CloseReason::connect);
    return accepted;
}
bool Connection::send(std::span<const std::uint8_t> bytes,std::uint64_t wall_ms,const Put& put) {
    bool idle=pending().empty();
    if (!submit(bytes,wall_ms)) return false;
    if (!idle) return true;
    return complete(put?put(pending()):std::nullopt);
}
bool Connection::poll(std::uint64_t now,Peer peer,bool readable,const Put& put) {
    if (!poll(now,peer,readable)) return false;
    while (!pending().empty()) {
        auto size=pending().size();
        auto written=put?put(pending()):std::nullopt;
        if (!complete(written)) return false;
        if (*written<size) break;
    }
    return true;
}

void Connection::close(CloseReason reason) {
    if (state_ == State::closed) return;
    state_ = State::closed;
    reason_ = reason;
    queue_.clear();
    send_time_.reset();
    offset_ = 0;
    started_.reset();
}

bool Connection::submit(std::span<const std::uint8_t> bytes, std::uint64_t wall_ms) {
    if (state_ != State::open || bytes.empty()) return false;
    sent_ += bytes.size();
    if (queue_.empty()) {
        send_time_ = wall_ms;
    } else {
        send_time_.reset();
        last_send_ = wall_ms;
    }
    queue_.emplace_back(bytes.begin(), bytes.end());
    return true;
}

std::span<const std::uint8_t> Connection::pending() const {
    if (queue_.empty()) return {};
    return std::span(queue_.front()).subspan(offset_);
}

bool Connection::complete(std::optional<std::size_t> written) {
    if (queue_.empty()) return false;
    if (!written || *written > pending().size()) {
        close(CloseReason::send);
        return false;
    }
    if (send_time_) last_send_ = *send_time_;
    send_time_.reset();
    offset_ += *written;
    if (offset_ == queue_.front().size()) {
        queue_.pop_front();
        offset_ = 0;
    }
    return true;
}

void Connection::received(std::size_t size) {
    // Web hosts can deliver buffered bytes before publishing OPEN.
    // Native reads remain gated by Channel::receive.
    if ((state_ != State::open && state_ != State::opening) || size == 0) return;
    started_.reset();
    received_ += size;
}
} // namespace ktmcore::network
