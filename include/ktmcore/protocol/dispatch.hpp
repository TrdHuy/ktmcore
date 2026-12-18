#pragma once

#include <ktmcore/serialization/bytes.hpp>
#include <map>
#include <set>
#include <span>

namespace ktmcore::protocol {
class DispatchTable {
public:
    // Boundaries form sorted non-overlapping half-open ranges.
    [[nodiscard]] bool configure(std::vector<std::uint32_t> boundaries,
                                 std::map<std::uint16_t, std::uint8_t> delimiters,
                                 std::set<std::uint16_t> binary);
    [[nodiscard]] bool accepts(std::int32_t command, std::span<const std::uint8_t> payload) const;

private:
    std::vector<std::uint32_t> boundaries_;
    std::map<std::uint16_t, std::uint8_t> delimiters_;
    std::set<std::uint16_t> binary_;
};
} // namespace ktmcore::protocol
