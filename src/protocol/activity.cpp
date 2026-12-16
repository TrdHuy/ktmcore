#include <ktmcore/protocol/activity.hpp>
#include "../text.hpp"

namespace ktmcore::protocol {
using serialization::List;
using serialization::Value;

Event round_event(std::string_view body) {
    const auto fields = split_fields(body);
    const auto step = parse_integer(fields.front());
    if (!step) return {};
    Event event{{"step", Value{*step}}};
    if (*step != 0 && *step != 1) return event;
    if (fields.size() < (*step == 0 ? 2u : 4u)) return {};
    List rows;
    for (auto entry : split_fields(fields[1], '|')) {
        const auto pair = split_fields(entry, '_');
        if (pair.size() != 2) return {};
        auto first = parse_integer(pair[0]), second = parse_integer(pair[1]);
        if (!first || !second) return {};
        rows.push_back(Value{List{Value{*first}, Value{*second}}});
    }
    if (*step == 0) {
        event["rows"].data = std::move(rows);
        return event;
    }
    const auto coins = parse_integer(fields[2]), remove = parse_integer(fields[3]);
    if (!coins || !remove || rows.size() != 1) return {};
    event["row"] = std::move(rows.front());
    event["coins"].data = *coins;
    event["remove"].data = *remove == 1;
    return event;
}

Event prayer_event(std::string_view body) {
    const auto fields = split_fields(body);
    const auto action = parse_integer(fields.front());
    if (!action || *action < 0 || *action > 2) return {};
    constexpr unsigned count[]{5,7,2};
    if (fields.size() < count[*action]) return {};
    std::int64_t values[7]{};
    const unsigned key = *action == 1 ? 3 : 1;
    for (unsigned i = 1; i < count[*action]; ++i) {
        if (i == key && *action != 2) continue;
        auto number = parse_integer(fields[i]);
        if (!number) return {};
        values[i] = *number;
    }
    Event result{{"action",Value{*action}}};
    result["key"].data = *action == 2 ? std::string{} : std::string(fields[key]);
    result["start"].data = *action == 2 ? values[1] > 0 : values[key + 2] == 1;
    result["claim"].data = *action != 2 && values[key + 1] == 1;
    result["left"].data = *action == 2 ? values[1] : values[key + 3];
    if (*action == 1) {
        result["rounds"].data = values[1];
        result["stop"].data = values[2];
    }
    return result;
}

Event shell_event(std::string_view body) {
    std::vector<std::int64_t> values;
    for (auto part : split_fields(body)) {
        auto number = parse_integer(part);
        if (!number) return {};
        values.push_back(*number);
    }
    if (values.size() < 2 || values[0] < 0 || values[0] > 3) return {};
    constexpr unsigned minimum[2][4]{{10,7,6,6},{10,12,9,7}};
    const auto kind = values[0];
    const bool success = values[1] == 1;
    if (values.size() < minimum[success][kind]) return {};
    const unsigned first = kind == 0 || (kind == 1 && success) ? 6 : kind == 1 ? 3 : 2;
    List enabled;
    for (unsigned i : {3,0,1,2}) enabled.push_back(Value{values[first + i] == 1});
    Event result{{"kind",Value{kind}}, {"success",Value{success}}, {"enabled",Value{std::move(enabled)}}};
    if (kind == 0) {
        result["storage"].data = values[2];
        result["stage"].data = values[3];
        result["pos"].data = values[4];
        result["bet"].data = values[5];
    } else if (kind == 1 && success) {
        result["pos"].data = values[2];
        result["ms"].data = values[3];
        result["count"].data = values[4];
        result["stage"].data = values[5];
        result["storage"].data = values[10];
        result["first"].data = values[11] == 1;
    } else if (kind == 1) {
        result["stage"].data = values[2];
    } else if (kind == 2 && success) {
        result["type"].data = values[6];
        result["item"].data = values[7];
        result["number"].data = values[8];
    } else if (kind == 3 && success) {
        result["number"].data = values[6];
    }
    return result;
}
} // namespace ktmcore::protocol
