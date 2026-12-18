#pragma once
#include <ktmcore/gameplay/bag.hpp>

namespace ktmcore::gameplay {
enum class ActivityState { join, open, ended, closed };
struct ActivitySlot { int hour{}, minute{}; };
struct Activity {
    int id{}, minimum{}, map{}, npc{};
    ActivityState state{};
    std::string name, tip;
    std::vector<int> weekdays;
    std::vector<ItemId> rewards;
    std::optional<std::vector<ActivitySlot>> slots;
};
struct ActivityTiming { ActivityState state; std::string all, next; };
struct RewardInfo {
    BagRecord record;
    int series{};
    bool eligible{};
};
struct ActivityReward {
    BagItem source;
    std::string name, icon;
    bool equipment{}, unbound{}, blocked{};
    int strong{};
};
struct DayEntry {
    int id{}, minimum{}, map{}, npc{};
    std::string name, next;
    ActivityState state{};
    std::vector<ActivityReward> rewards;
};
struct Calendar {
    using Catalog = std::unordered_map<ItemId,RewardInfo>;
    int level{}, day{};
    std::vector<DayEntry> entries;
    static ActivityTiming listing(const Activity& activity, std::int64_t now_ms);
    static std::string warning(const Activity& activity, int level, bool can_move);
    static ActivityReward preview(ItemId id, const RewardInfo& info, const std::string& fallback);
    static Calendar select(std::span<const Activity> schedule, int selected, std::int64_t now_ms,
                           int level, const Catalog& catalog, const std::string& fallback = {});
};
} // namespace ktmcore::gameplay
