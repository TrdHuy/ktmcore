#include <ktmcore/protocol/welfare.hpp>
#include "../text.hpp"

namespace ktmcore::protocol {
using std::int64_t;
using std::to_string;

void Welfare::daily(bool online, bool open, int record, int step, std::string_view history,
                    std::vector<Prize> gifts, int64_t now) {
    *this = Welfare{};
    mode_ = online ? Mode::online : Mode::weekly;
    record_ = record;
    step_ = step;
    received_ms_ = now;
    if (!open) return;
    for (auto& prize : gifts) {
        if (!online) prize.id = prize.threshold;
        const auto receipt = received(history,static_cast<int>(prize.id));
        if (prize.id <= step && receipt.valid)
            prize.goods = to_string(receipt.id) + "," + to_string(receipt.amount);
        rows_.push_back({std::move(prize),0});
    }
    refresh();
}

void Welfare::refresh() {
    std::vector<Step> steps;
    for (const auto& row : rows_)
        steps.push_back({static_cast<int>(row.prize.id),static_cast<int>(row.prize.threshold)});
    int next = -1;
    if (mode_ == Mode::online) next = online_reward(steps,record_,step_,received_ms_,received_ms_).current;
    else if (auto index = weekly_reward(steps,record_,step_).index) next = steps[*index].threshold;
    for (auto& row : rows_)
        row.state = row.prize.id <= step_ ? 2 : int(next != -1 && row.prize.id == next);
}

void Welfare::milestones(bool level, int progress, std::vector<std::uint32_t> flags, std::vector<Prize> gifts) {
    *this = Welfare{};
    mode_ = level ? Mode::level : Mode::series;
    record_ = progress;
    for (auto& prize : gifts) {
        const int position = static_cast<int>(rows_.size()) + 1;
        const bool eligible = progress >= prize.threshold;
        if (eligible && !flags.empty() && !flagged(flags,reward_bit(position,level,true))) hints_.insert(position);
        int status = 0;
        if (eligible && prize.id >= 0)
            status = flagged(flags,reward_bit(static_cast<int>(prize.id),level,false)) ? 2 : 1;
        std::string goods;
        for (auto [id,quantity] : items(prize.goods)) {
            if (!goods.empty()) goods += '|';
            goods += to_string(id) + "," + to_string(quantity);
        }
        prize.goods = std::move(goods);
        rows_.push_back({std::move(prize),status});
    }
}

std::optional<std::string> Welfare::claim(int64_t role, int64_t id) const {
    if (rolling_) return {};
    for (const auto& row : rows_) {
        if (row.state != 1) continue;
        if (mode_ == Mode::online || mode_ == Mode::weekly) return to_string(role);
        if (row.prize.id == id) return to_string(role) + ":" + to_string(id);
    }
    return {};
}

std::optional<int64_t> Welfare::reward(std::string_view text) {
    const bool level = mode_ == Mode::level;
    if (!level && mode_ != Mode::series) return {};
    const auto fields = split_fields(text);
    if (fields.size() != (level ? 2u : 3u)) return {};
    auto id = parse_integer(fields[1]), status = parse_integer(fields[level ? 0 : 2]);
    if (!id || !status) return {};
    if (*status == 1) {
        hints_.erase(*id);
        for (auto& row : rows_) {
            if (row.prize.id != *id) continue;
            row.state = 2;
            break;
        }
    }
    return status;
}

bool Welfare::roll(std::string_view text, int64_t now) {
    if (rolling_ || (mode_ != Mode::online && mode_ != Mode::weekly)) return false;
    auto fields = split_fields(text);
    if (fields.size() != 5 || fields[1] != "1") return false;
    const auto goods = split_fields(fields[4],',');
    if (goods.size() < 2 || !parse_integer(goods[0]) || !parse_integer(goods[1])) return false;
    auto step = parse_integer(fields[2]), record = parse_integer(fields[3]);
    if (!step || !record || *step < INT32_MIN || *step > INT32_MAX ||
        *record < INT32_MIN || *record > INT32_MAX) return false;
    rolling_ = Roll{now,static_cast<int>(*step),static_cast<int>(*record),std::string(fields[4])};
    return true;
}

bool Welfare::advance(int64_t now, double delta) {
    if (!rolling_) return false;
    auto& roll = *rolling_;
    if (delta < 0) roll.elapsed = (static_cast<double>(now) - static_cast<double>(roll.start)) / 1000.0;
    else if (roll.published) roll.elapsed += delta;
    roll.published = true;
    if (!(static_cast<float>(roll.elapsed) >= 7.0f)) return false;
    received_ms_ = now;
    step_ = roll.step;
    record_ = roll.record;
    for (auto& row : rows_) if (row.prize.id == step_) row.prize.goods = roll.goods;
    rolling_.reset();
    refresh();
    return true;
}

bool WelfareTabs::open(int kind) {
    if (kind <= 0 || !tabs_.insert(kind).second) return false;
    waiting_ = kind;
    return true;
}

std::optional<int> WelfareTabs::receive(int code) {
    if (dismissed_ || code <= 0) return {};
    const int kind = tabs_.contains(code) ? code : code - 1;
    if (!tabs_.contains(kind)) return {};
    if (waiting_ == code) {
        replied_ = code;
        waiting_ = 0;
    }
    return kind;
}
} // namespace ktmcore::protocol
