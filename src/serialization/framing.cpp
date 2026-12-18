#include <ktmcore/serialization/framing.hpp>

#include <algorithm>

namespace ktmcore::serialization {
namespace {
std::uint32_t read_u32(const std::uint8_t* data) {
    return data[0] | (data[1] << 8) | (data[2] << 16) | (std::uint32_t{data[3]} << 24);
}

void write_u32(std::uint8_t* data, std::uint32_t value) {
    for (int i = 0; i < 4; ++i) {
        data[i] = static_cast<std::uint8_t>(value >> (8 * i));
    }
}

std::uint32_t crc32(std::span<const std::uint8_t> data) {
    std::uint32_t crc = 0xffffffffu;
    for (auto byte : data) {
        crc ^= byte;
        for (int i = 0; i < 8; ++i) {
            crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320u : 0u);
        }
    }
    return ~crc;
}
} // namespace

Bytes encode_client_frame(std::uint16_t command, std::span<const std::uint8_t> body,
                          std::uint32_t ticks, std::uint8_t mask, std::uint16_t command_offset) {
    if (body.size() > 131060) return {};
    const auto id = command > 100 ? command + command_offset : command;
    Bytes frame(11 + body.size());
    write_u32(frame.data(), static_cast<std::uint32_t>(body.size() + 7));
    frame[4] = static_cast<std::uint8_t>(id);
    frame[5] = static_cast<std::uint8_t>(id >> 8);
    write_u32(frame.data() + 7, ticks);
    std::copy(body.begin(), body.end(), frame.begin() + 11);
    frame[6] = static_cast<std::uint8_t>((crc32(std::span(frame).subspan(7)) % 255) ^ (id % 255));
    for (auto& byte : frame) byte ^= mask;
    return frame;
}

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
