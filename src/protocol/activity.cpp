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

void Monthly::load(bool owned, int current, std::string days, std::vector<int> gifts) {
    if (gifts.empty()) return;
    owned_ = owned;
    current_ = current;
    days_ = std::move(days);
    gifts_ = std::move(gifts);
    selected_ = -1;
}

int Monthly::state(int day) const {
    return day < 1 ? 2 : day_state(days_,current_,day).value_or(2);
}

int Monthly::status(int day) const {
    const auto value = state(day);
    if (value == 1) return 2;
    return value == 0 && owned_ && day <= 30 ? 1 : 0;
}

std::optional<std::string> Monthly::claim(std::int64_t role, int day) {
    if (!owned_ || day < 1 || day > 30 || state(day) != 0 || selected_ != -1) return {};
    if (std::find(gifts_.begin(),gifts_.end(),day) == gifts_.end()) return {};
    selected_ = day;
    return std::to_string(role) + ":" + std::to_string(day);
}

std::optional<std::int64_t> Monthly::reply(std::string_view text) {
    if (selected_ <= 0) return {};
    const auto fields = split_fields(text);
    if (fields.size() < 2) return {};
    auto code = parse_integer(fields[1]);
    if (!code) return {};
    if (*code == 0) days_ = update_day(days_, selected_, 1);
    selected_ = -1;
    return code;
}

DrawStatus draw_status(std::int64_t kind, std::size_t count) {
    constexpr std::size_t minimum[] = {1,2,1,3};
    if (!count) return DrawStatus::missing;
    if (kind < 0 || kind > 3) return DrawStatus::ignore;
    return count >= minimum[kind] ? DrawStatus::accept : DrawStatus::short_reply;
}

std::optional<std::string> event_request(EventKind kind, std::int64_t action, std::int64_t argument) {
    switch (kind) {
    case EventKind::shells:
        if (action >= 0 && action <= 3)
            return std::to_string(action) + ":" + std::to_string(action == 1 ? argument : -1);
        break;
    case EventKind::rounds:
        if (action >= -1 && action <= 4) return std::to_string(action);
        break;
    case EventKind::prayer:
        if (action >= 0 && action <= 2) return std::to_string(action);
        break;
    case EventKind::draw:
        if (action == 1 && argument >= 1 && argument <= 3) return "1:" + std::to_string(argument);
        if (action == 2) return "2";
        break;
    }
    return {};
}

BonusPage bonus_page(BonusKind kind, std::string_view state, std::span<const Prize> gifts,
                     std::int64_t display_fallback) {
    BonusPage page;
    if (state.empty()) return page;
    const auto fields = split_fields(state);
    const bool strict = kind == BonusKind::total || kind == BonusKind::spending;
    const auto amount = fields.size() == 2 ? parse_integer(fields[1]) : std::nullopt;
    if (fields.size() != 2 || (strict && !amount)) {
        page.invalid_total = strict;
        return page;
    }
    page.summary = BonusSummary{hint(state),amount.value_or(display_fallback)};
    if (gifts.empty()) return page;
    if (kind == BonusKind::first) {
        const auto flag = parse_integer(fields[0]);
        if (!flag) return page;
        std::string goods;
        for (const auto& prize : gifts) {
            if (!goods.empty()) goods += '|';
            goods += std::to_string(prize.id) + "," + std::to_string(prize.threshold);
        }
        page.rows.push_back({kind,{-1,0,std::move(goods)},*flag,0});
        return page;
    }
    const auto flags = split_fields(fields[0],',');
    if (!amount || flags.size() != gifts.size()) return page;
    for (std::size_t i = 0; i < gifts.size(); ++i) {
        auto flag = parse_integer(flags[i]);
        if (!flag) {
            page.rows.clear();
            break;
        }
        page.rows.push_back({kind,gifts[i],*flag,*amount});
    }
    return page;
}

BonusUpdate bonus_update(std::string_view text, std::span<BonusRow> rows) {
    const auto fields = split_fields(text);
    if (fields.size() != 3) return {};
    auto status = parse_integer(fields[0]), id = parse_integer(fields[1]);
    if (!status || !id) return {};
    const auto kind = static_cast<BonusKind>(*id);
    if (kind != BonusKind::first && kind != BonusKind::daily &&
        kind != BonusKind::total && kind != BonusKind::spending) return {};
    if (*status == -1 || *status == -20 || *status == -10 ||
        (kind == BonusKind::daily ? *status == -5 : *status == -30))
        return {false,kind,status};
    auto flags = split_fields(fields[2],',');
    auto first = parse_integer(flags.front());
    auto remaining = flags.size();
    const auto matches = [kind](const BonusRow& row) { return row.activity == kind; };
    if (!first || remaining > static_cast<std::size_t>(std::count_if(rows.begin(),rows.end(),matches))) return {};
    for (auto& row : rows) {
        if (!matches(row)) continue;
        row.state = *first;
        if (!--remaining) break;
    }
    return {true,kind,{}};
}
} // namespace ktmcore::protocol
