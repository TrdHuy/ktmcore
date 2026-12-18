#pragma once
#include <string_view>

namespace ktmcore::protocol {
// The reference tests one UTF-16 code unit at a time. Supplementary letters
// are therefore not counted even if the platform classifies them as words.
[[nodiscard]] bool has_word(std::u32string_view text);
} // namespace ktmcore::protocol
