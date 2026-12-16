#pragma once
#include <ktmcore/gameplay/targeting.hpp>

namespace ktmcore::gameplay {
struct Task {
    int id{}, category{}, prev = -1, next = -1, kind{}, count{};
    int source{}, destination{}, target{}, source_map{}, destination_map{}, target_map{};
    int minimum{}, maximum{};
    std::string title, description, rewards, props, target_position;
    std::int64_t experience{}, silver{}, bound_silver{}, bound_coins{};
    bool has_locations = true;
};

struct ActiveTask {
    std::int64_t db{};
    int id{}, progress{}, fourth{}, fifth{};
};
struct Goal {
    enum Type { none, npc, monster, gather, use, map };
    Type type = none;
    int region{}, id{};
    bool pickup{}, local_only{};
    std::optional<Position> point{};
    std::optional<std::int64_t> db{};
};
struct QuestItem { std::string name, icon; int series{}; };
using QuestItems = std::unordered_map<ItemId,QuestItem>;
struct TaskReward {
    std::string name, icon;
    protocol::Item source;
    int series{}, strong = 100;
};
struct TaskDetail {
    int id{};
    std::string title, text, range, rewards, progress;
    bool done{}, eligible{};
    std::vector<TaskReward> items;
    std::int64_t db = -1;
};
struct ChainLink { int id; std::string name; bool done; };
class Tasks {
public:
    std::vector<ActiveTask> active;
    std::unordered_set<int> completed;
    std::unordered_map<int,int> latest;
    void start(std::span<const Task> rows, std::span<const ActiveTask> tasks,
               std::span<const std::pair<int,int>> history);
    const Task* definition(int id) const;
    const Task* next(int category) const;
    const ActiveTask* by_db(std::int64_t db) const;
    const ActiveTask* by_id(int id, std::int64_t db = -1) const;
    bool ready(const ActiveTask& task) const;
    std::string receive(int command, ActiveTask event);
    std::uint32_t task_color(int id) const;
    static std::string title(const Task& row);
    Goal goal(int id, int level) const;
    static Goal destination(const Task& row, bool complete);
    static std::string number(std::int64_t value);
    static std::string money(std::int64_t value);
    std::vector<ChainLink> chain(int kind) const;
    std::optional<TaskDetail> detail(int id, int level, const QuestItems& items) const;
private:
    std::unordered_map<int,Task> definitions_;
    std::unordered_map<int,int> roots_;
};

struct QuestCasting : Casting {
    int quest{}, code{}, skill_id = -1;
    ActorId monster = -1;
    void queue_quest(int task, int template_id, ActorId unit, int id);
    void stop_quest();
    void reset();
    bool valid_quest(int task, const Goal& goal, const Tasks& tasks, const Population& data) const;
    void cancel_input();
};
} // namespace ktmcore::gameplay
