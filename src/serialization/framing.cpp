#include <ktmcore/serialization/framing.hpp>

#include <algorithm>

namespace ktmcore::serialization {
namespace {
std::uint32_t read_u32(const std::uint8_t* data) {
    return data[0] | (data[1] << 8) | (data[2] << 16) | (std::uint32_t{data[3]} << 24);
}
} // namespace

std::vector<Frame> ServerFrameReader::feed(std::span<const std::uint8_t> bytes,
                                            std::uint16_t command_offset) {
    std::vector<Frame> result;
    auto fill = [&](std::size_t size) {
        const auto part = bytes.first(std::min(size - pending_.size(), bytes.size()));
        pending_.insert(pending_.end(), part.begin(), part.end());
        bytes = bytes.subspan(part.size());
        return pending_.size() == size;
    };
    while (!failed_ && !bytes.empty()) {
        if (pending_.size() < 4 && !fill(4)) {
            break;
        }
        const auto length = read_u32(pending_.data());
        if (length < 2 || length > 131071) {
            failed_ = true;
            pending_.clear();
            break;
        }
        if (!fill(length + 4)) {
            break;
        }
        const int command = pending_[4] | (pending_[5] << 8);
        result.push_back({command > 100 ? command - command_offset : command,
                          Bytes(pending_.begin() + 6, pending_.end())});
        pending_.clear();
    }
    return result;
}
} // namespace ktmcore::serialization
