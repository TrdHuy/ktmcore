#include <ktmcore/protocol/activity.hpp>
#include "../text.hpp"
#include <algorithm>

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

bool flagged(std::span<const std::uint32_t> words, std::int64_t bit) {
    if (bit < 0 || static_cast<std::uint64_t>(bit / 32) >= words.size()) return false;
    return (words[bit / 32] & (1u << (bit % 32))) != 0;
}

std::int64_t reward_bit(std::int32_t index, bool by_level, bool badge) {
    const std::int64_t position = index;
    if (by_level) return 2 * position + 1;
    return std::min<std::int64_t>(position - badge, 31);
}

RewardState reward_state(std::span<const Step> steps, int progress,
                         std::span<const std::uint32_t> flags, int id, bool by_level) {
    RewardState result{};
    for (std::size_t i = 0; i < steps.size(); ++i) {
        const auto& step = steps[i];
        if (progress < step.threshold) continue;
        if (!flagged(flags, reward_bit(static_cast<int>(i + 1), by_level, true))) result.available = true;
        if (id == step.id && result.state == 0)
            result.state = flagged(flags, reward_bit(id, by_level, false)) ? 2 : 1;
    }
    return result;
}

OnlineReward online_reward(std::span<const Step> steps, int seconds, int claimed,
                           std::int64_t received, std::int64_t now) {
    int current = INT32_MAX, next = INT32_MAX;
    for (const auto& step : steps) {
        if (step.id > seconds) next = std::min(next, step.id);
        if (step.id > claimed && seconds > step.threshold) current = std::min(current, step.id);
    }
    const auto elapsed = static_cast<std::int32_t>(static_cast<std::uint32_t>(now) -
                                                   static_cast<std::uint32_t>(received));
    const auto maximum = static_cast<std::int64_t>(steps.size());
    return {std::int64_t{seconds} + elapsed / 1000, current != INT32_MAX,
            current <= maximum ? current : -1, next <= maximum ? next : -1};
}

WeeklyReward weekly_reward(std::span<const Step> steps, int days, int claimed) {
    const auto wanted = std::int64_t{claimed} + 1;
    if (days <= wanted) return {false, std::nullopt};
    for (std::size_t i = 0; i < steps.size(); ++i) {
        if (steps[i].threshold == wanted) return {true, i};
    }
    return {true, std::nullopt};
}

std::optional<int> day_state(std::string_view days, int current, int day) {
    if (days.empty()) return 2;
    if (day < 0) return 1;
    if (day > current) return 2;
    if (day == current && static_cast<std::size_t>(day) > days.size()) return 0;
    if (!day || static_cast<std::size_t>(day) > days.size()) return std::nullopt;
    return days[day - 1] - '0';
}

std::string update_day(std::string_view days, int day, int value) {
    std::string result(days);
    if (day > 0 && static_cast<std::size_t>(day) <= days.size())
        result.replace(day - 1, 1, std::to_string(value));
    return result;
}

std::int32_t quote_price(std::int32_t listed, std::int32_t custom, int currency, int discount) {
    if (currency == 2 || currency == 3) return custom;
    if (discount <= 0) return listed;
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(listed) * discount) / 100;
}

bool hint(std::string_view text) {
    for (auto field : split_fields(text.substr(0, text.find(':')), ','))
        if (field == "1") return true;
    return false;
}

namespace {
std::optional<std::int32_t> number(std::string_view text) {
    while (!text.empty() && static_cast<unsigned char>(text.front()) <= 32) text.remove_prefix(1);
    while (!text.empty() && static_cast<unsigned char>(text.back()) <= 32) text.remove_suffix(1);
    auto value = parse_integer(text);
    if (!value || *value < INT32_MIN || *value > INT32_MAX) return std::nullopt;
    return static_cast<std::int32_t>(*value);
}
} // namespace

Receipt received(std::string_view text, int index) {
    const auto entries = split_fields(text, '|');
    if (index < 0 || static_cast<std::size_t>(index) >= entries.size()) return {false,-1,-1};
    auto pair = split_fields(entries[index], ',');
    if (pair.size() != 2) return {false,-1,-1};
    auto id = number(pair[0]), amount = number(pair[1]);
    if (!id) return {false,-1,-1};
    return {amount.has_value(), *id, amount.value_or(-1)};
}

std::vector<std::pair<std::int32_t,std::int32_t>> items(std::string_view text) {
    std::vector<std::pair<std::int32_t,std::int32_t>> result;
    for (auto entry : split_fields(text, '|')) {
        auto pair = split_fields(entry, ',');
        if (pair.size() < 2) continue;
        auto id = number(pair[0]), amount = number(pair[1]);
        if (id && amount) result.emplace_back(*id, *amount);
    }
    return result;
}
} // namespace ktmcore::protocol
