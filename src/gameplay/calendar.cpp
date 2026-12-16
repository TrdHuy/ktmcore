#include <ktmcore/gameplay/calendar.hpp>
#include <algorithm>

namespace ktmcore::gameplay {
namespace {
constexpr std::int64_t day_ms = 86400000;
std::string padded(int n) { return (n >= 0 && n < 10 ? "0" : "")+std::to_string(n); }
void append(std::string& line, const std::string& text) {
    if (!line.empty()) line += ", ";
    line += text;
}
}
ActivityTiming Calendar::listing(const Activity& activity, std::int64_t now_ms) {
    if (!activity.slots) return {activity.state,"Toàn ngày","Toàn ngày"};
    auto elapsed = now_ms%day_ms;
    auto minute = elapsed/60000%60;
    auto hour = elapsed/3600000;
    int first = -1;
    bool later = false;
    std::vector<std::string> remaining;
    ActivityTiming result{activity.state,{},{}};
    for (auto slot : *activity.slots) {
        auto label = padded(slot.hour)+":"+padded(slot.minute);
        append(result.all,label);
        if (slot.hour == hour && first == -1) first = slot.minute;
        if (slot.hour > hour) later = true;
        if ((std::int64_t(slot.hour)*60+slot.minute)*60000 >= elapsed) remaining.push_back(label);
    }
    if (result.state != ActivityState::closed) {
        // Only the first slot in the current hour affects the state. Minutes 1–4
        // and exactly 10 after that slot deliberately retain the configured state.
        if (activity.slots->empty()) result.state = ActivityState::join;
        else if (first < 0) result.state = later ? ActivityState::join : ActivityState::ended;
        else if (minute <= first) result.state = ActivityState::join;
        else if (minute-first >= 5 && minute-first < 10) result.state = ActivityState::open;
        else if (minute-first > 10) result.state = ActivityState::ended;
    }
    std::sort(remaining.begin(),remaining.end());
    if (!remaining.empty()) result.next = remaining.front();
    if (remaining.size() > 1) append(result.next,remaining[1]);
    return result;
}

std::string Calendar::warning(const Activity& activity, int level, bool can_move) {
    if (activity.id == 5 && level < activity.minimum)
        return "Bạch Hổ Đường yêu cầu cấp "+std::to_string(activity.minimum)+"!";
    if (!activity.tip.empty()) return activity.tip;
    return can_move ? "" : "Bạn đang bị trạng thái khống chế, không thể di chuyển!";
}

ActivityReward Calendar::preview(ItemId id, const RewardInfo& info, const std::string& fallback) {
    BagItem row;
    row.item.id = id;
    row.item.count = 1;
    row.strong = 100;
    row.series = info.series;
    auto& item = info.record;
    return {row,item.name,item.icon.empty() ? fallback : item.icon,item.equipment,!item.equipment,
            item.equipment && !info.eligible,item.equipment ? 100 : -1};
}

Calendar Calendar::select(std::span<const Activity> schedule, int selected, std::int64_t now_ms,
                          int level, const Catalog& items, const std::string& fallback) {
    int weekday = selected ? selected : 2+int((now_ms/day_ms)%7);
    Calendar result{level,weekday,{}};
    for (auto& activity : schedule) {
        if (std::find(activity.weekdays.begin(),activity.weekdays.end(),weekday) == activity.weekdays.end()) continue;
        auto timing = listing(activity,now_ms);
        DayEntry entry{activity.id,activity.minimum,activity.map,activity.npc,activity.name,timing.next,timing.state,{}};
        for (auto id : activity.rewards)
            if (items.contains(id)) entry.rewards.push_back(preview(id,items.at(id),fallback));
        result.entries.push_back(std::move(entry));
    }
    return result;
}
} // namespace ktmcore::gameplay
