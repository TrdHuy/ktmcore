#include <ktmcore/serialization/legacy.hpp>

namespace ktmcore::serialization {
bool configured(EnvelopeSpec spec, std::string_view alphabet) {
    if (spec.table.size() != 65 || spec.salt.empty() || spec.vector.size() != 16 || alphabet.empty())
        return false;
    for (const char symbol : alphabet)
        if (spec.table.find(symbol) == std::string_view::npos) return false;
    return true;
}

std::optional<Bytes> make_prefix(EnvelopeSpec spec, std::string_view alphabet,
                                  std::span<const std::uint8_t> samples) {
    if (!configured(spec,alphabet) || samples.size() < 4 || samples.size() > 7) return {};
    Bytes result{static_cast<std::uint8_t>(samples.size())};
    for (const auto index : samples) {
        if (index >= alphabet.size()) return {};
        result.push_back(static_cast<std::uint8_t>(spec.table.find(alphabet[index])));
    }
    return result;
}

bool valid_plain(std::span<const std::uint8_t> plain, std::span<const std::uint8_t> prefix,
                 EnvelopeSpec spec, std::string_view alphabet) {
    if (plain.empty() || !configured(spec,alphabet) || prefix.empty() ||
        prefix.front() < 4 || prefix.front() > 7 || prefix.size() != prefix.front() + 1u) return false;
    for (auto index : prefix.subspan(1)) if (index >= spec.table.size()) return false;
    return true;
}
} // namespace ktmcore::serialization
