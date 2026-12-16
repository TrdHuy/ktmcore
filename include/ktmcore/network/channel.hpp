#pragma once

#include <ktmcore/network/websocket.hpp>
#include <ktmcore/protocol/dispatch.hpp>
#include <ktmcore/serialization/framing.hpp>

namespace ktmcore::network {
// One reader per session. Reset it when replacing a peer, preserving the
// configured allowlist. The host owns the socket and supplies its observations.
class Channel {
public:
    [[nodiscard]] protocol::DispatchTable& table() { return table_; }
    [[nodiscard]] bool failed() const { return reader_.failed(); }
    void reset() { reader_.reset(); }
    [[nodiscard]] std::vector<serialization::Frame> receive(
        Connection& link, std::span<const std::uint8_t> chunk, std::uint16_t offset = 0);
    [[nodiscard]] std::vector<serialization::Frame> drain(WebSocketStream& link, std::uint16_t offset = 0);
private:
    [[nodiscard]] std::vector<serialization::Frame> decode(
        std::span<const std::uint8_t> chunk, std::uint16_t offset);
    serialization::ServerFrameReader reader_;
    protocol::DispatchTable table_;
};
} // namespace ktmcore::network
