#include <ktmcore/protocol/dispatch.hpp>

#include <algorithm>
#include <functional>

namespace ktmcore::protocol {
bool DispatchTable::configure(std::vector<std::uint32_t> boundaries,
                              std::map<std::uint16_t, std::uint8_t> delimiters,
                              std::set<std::uint16_t> binary) {
    if (boundaries.size() % 2 || (!boundaries.empty() && boundaries.back() > 65536)) return false;
    if (std::adjacent_find(boundaries.begin(), boundaries.end(), std::greater_equal<>{}) != boundaries.end())
        return false;
    boundaries_ = std::move(boundaries);
    delimiters_ = std::move(delimiters);
    binary_ = std::move(binary);
    return true;
}

bool DispatchTable::accepts(std::int32_t command, std::span<const std::uint8_t> payload) const {
    if (command < 0 || command > UINT16_MAX) return false;
    const auto id = static_cast<std::uint16_t>(command);
    if (auto it = delimiters_.find(id); it != delimiters_.end())
        return std::find(payload.begin(), payload.end(), it->second) != payload.end();
    if (binary_.contains(id)) return true;
    const auto next = std::upper_bound(boundaries_.begin(), boundaries_.end(), id);
    return (next - boundaries_.begin()) % 2 == 1;
}
} // namespace ktmcore::protocol
