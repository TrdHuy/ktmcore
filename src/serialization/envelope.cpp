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
} // namespace ktmcore::serialization
