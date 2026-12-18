#include <ktmcore/serialization/envelope.hpp>

namespace ktmcore::serialization {
std::optional<Bytes> envelope_seed(std::span<const std::uint8_t> prefix, std::string_view table) {
    if (prefix.empty() || prefix[0] < 4 || prefix[0] > 7 || prefix.size() != prefix[0] + 1u)
        return std::nullopt;
    Bytes seed;
    for (auto code : prefix.subspan(1)) {
        if (code >= table.size()) return std::nullopt;
        seed.push_back(static_cast<std::uint8_t>(table[code]));
    }
    return seed;
}

Bytes pad_envelope(std::span<const std::uint8_t> data) {
    Bytes result(data.begin(), data.end());
    const auto size = static_cast<std::uint8_t>(16 - data.size() % 16);
    result.insert(result.end(), size, size);
    return result;
}

bool unpad_envelope(Bytes& block) {
    if (block.empty() || block.size() % 16 != 0) return false;
    const auto count = block.back();
    if (count == 0 || count > 16) return false;
    for (auto byte : std::span(block).last(count)) {
        if (byte != count) return false;
    }
    block.resize(block.size() - count);
    return true;
}

std::optional<EnvelopeView> split_envelope(std::span<const std::uint8_t> input) {
    if (input.empty() || input[0] < 4 || input[0] > 7) return std::nullopt;
    const unsigned start = input[0] + 1;
    if (input.size() <= start || (input.size() - start) % 4 != 0) return std::nullopt;
    return EnvelopeView{input.first(start), input.subspan(start)};
}

namespace {
constexpr std::size_t header_size = 136;
constexpr std::size_t mask_size = 128;
} // namespace

bool ResourceBlock::open(Bytes data, std::span<const std::uint8_t> mask) {
    if (data.size() < header_size || mask.size() != mask_size) return false;
    mask_.assign(mask.begin(), mask.end());
    data_ = std::move(data);
    const auto count = data_.size() - header_size;
    width_ = (count + 3) / 4;
    tail_ = count > 3 * width_ ? count - 3 * width_ : 0;
    cursor_ = 0;
    return true;
}

bool ResourceBlock::encode() {
    if (mask_.empty()) return false;
    auto payload = std::span(data_).subspan(header_size);
    for (std::size_t i = 0; i < payload.size(); ++i) payload[i] ^= mask_[i % mask_size];
    for (std::size_t i = 0; i < tail_; i += 2) std::swap(payload[2 * width_ + i], payload[3 * width_ + i]);
    for (std::size_t i = 1; i < width_; i += 2) std::swap(payload[i], payload[width_ + i]);
    return true;
}

BlockStep ResourceBlock::step(std::size_t budget) {
    if (!budget || mask_.empty()) return BlockStep::invalid;
    auto payload = std::span(data_).subspan(header_size);
    const auto total = width_ + tail_ + payload.size();
    // The reference counts a skipped swap as an operation as well.
    while (cursor_ < total && budget > 0) {
        --budget;
        if (cursor_ < width_) {
            if (cursor_ % 2) std::swap(payload[cursor_], payload[cursor_ + width_]);
        } else if (cursor_ < width_ + tail_) {
            const auto i = cursor_ - width_;
            if (i % 2 == 0) std::swap(payload[2 * width_ + i], payload[3 * width_ + i]);
        } else {
            const auto i = cursor_ - width_ - tail_;
            payload[i] ^= mask_[i % mask_size];
        }
        ++cursor_;
    }
    return cursor_ == total ? BlockStep::complete : BlockStep::busy;
}
} // namespace ktmcore::serialization
