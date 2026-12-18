#include <ktmcore/session/conversion.hpp>
#include "../text.hpp"
#include <array>
#include <utility>

namespace ktmcore::session {
std::optional<Destination> Conversion::target(std::string_view payload, std::int64_t role, bool has_character) {
    if (waiting_ || role <= 0 || !has_character) return {};
    const auto parts = split_fields(payload);
    std::array<std::int32_t,6> fields;
    if (parts.size() != fields.size()) return {};
    for (std::size_t i = 0; i < fields.size(); ++i) {
        auto n = parse_integer(parts[i]);
        if (!n || *n < INT32_MIN || *n > INT32_MAX) return {};
        fields[i] = static_cast<std::int32_t>(*n);
    }
    if (fields[0] != role || fields[1] <= 0 || fields[2] < 0 || fields[3] < 0) return {};
    waiting_ = true;
    return Destination{fields[1],fields[2],fields[3],fields[5] > 0};
}

Leave Conversion::leave(std::int64_t role, protocol::Trade& trade, std::int64_t team) {
    cancellation_ = trade.change(role,{4,{}});
    if (!cancellation_) trade.clear();
    return {true,team != -1};
}

std::optional<std::string> Conversion::cancel() { return std::exchange(cancellation_,std::nullopt); }
} // namespace ktmcore::session
