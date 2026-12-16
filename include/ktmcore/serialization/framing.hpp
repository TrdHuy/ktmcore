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
