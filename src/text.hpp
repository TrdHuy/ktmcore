#pragma once

#include <charconv>
#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

namespace ktmcore {
inline std::optional<std::int64_t> parse_integer(std::string_view text) {
    if (text.starts_with('+')) {
        text.remove_prefix(1);
        if (text.starts_with('-')) return std::nullopt;
    }
    if (text.empty()) return std::nullopt;
    std::int64_t value;
    const auto end = text.data() + text.size();
    auto result = std::from_chars(text.data(), end, value);
    if (result.ec != std::errc{} || result.ptr != end) return std::nullopt;
    return value;
}

inline std::vector<std::string_view> split_fields(std::string_view input, char delimiter = ':') {
    std::vector<std::string_view> result;
    for (;;) {
        const auto separator = input.find(delimiter);
        result.push_back(input.substr(0, separator));
        if (separator == std::string_view::npos) return result;
        input.remove_prefix(separator + 1);
    }
}
} // namespace ktmcore
