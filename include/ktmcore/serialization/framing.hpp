#pragma once

#include <cstdint>
#include <span>
#include <vector>

namespace ktmcore::serialization {
using Bytes = std::vector<std::uint8_t>;

struct Frame {
    std::int32_t command;
    Bytes body;
    bool operator==(const Frame&) const = default;
};

// Returns an empty vector when the payload cannot fit in a client frame.
[[nodiscard]] Bytes encode_client_frame(std::uint16_t command, std::span<const std::uint8_t> body,
                                        std::uint32_t ticks, std::uint8_t mask,
                                        std::uint16_t command_offset = 0);

// A malformed declaration stops decoding until reset. Valid frames before it
// in the same chunk are still returned in order.
class ServerFrameReader {
public:
    [[nodiscard]] bool failed() const noexcept { return failed_; }
    void reset() noexcept { pending_.clear(); failed_ = false; }
    [[nodiscard]] std::vector<Frame> feed(std::span<const std::uint8_t> bytes,
                                          std::uint16_t command_offset = 0);

private:
    Bytes pending_;
    bool failed_ = false;
};
} // namespace ktmcore::serialization
