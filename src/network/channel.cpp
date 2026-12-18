#include <ktmcore/network/channel.hpp>
#include <algorithm>

namespace ktmcore::network {
using serialization::Frame;
std::vector<Frame> Channel::decode(std::span<const std::uint8_t> chunk, std::uint16_t offset) {
    auto frames = reader_.feed(chunk,offset);
    std::erase_if(frames,[this](const Frame& frame) { return !table_.accepts(frame.command,frame.body); });
    return frames;
}

std::vector<Frame> Channel::receive(Connection& link, std::span<const std::uint8_t> chunk, std::uint16_t offset) {
    if (link.state() != State::open || chunk.empty()) return {};
    link.received(chunk.size());
    auto frames = decode(chunk,offset);
    if (failed()) link.close(CloseReason::receive);
    return frames;
}

std::vector<Frame> Channel::drain(WebSocketStream& link, std::uint16_t offset) {
    auto data = link.read();
    // A peer may close immediately after its last buffered packet.
    if (data.empty()) return {};
    auto frames = decode(data,offset);
    if (failed()) link.close(CloseReason::receive);
    return frames;
}
} // namespace ktmcore::network
