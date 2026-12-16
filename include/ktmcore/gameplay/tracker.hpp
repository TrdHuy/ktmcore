#pragma once
#include <ktmcore/gameplay/tasks.hpp>

namespace ktmcore::gameplay {
struct TaskHint { std::string text; Goal goal; };
struct MiniTask {
    int id{};
    std::int64_t db{};
    bool done{};
    std::string title, progress;
    TaskHint hint;
};
struct TaskArea { std::string name; std::vector<int> maps; };

struct Tracker {
    std::unordered_map<int,std::string> names, maps;
    std::unordered_map<int,TaskArea> groups;
    QuestItems items;
    std::string place(int code) const;
    std::string props(std::string_view codes) const;
    std::optional<std::pair<bool,Point>> use_target(const Task& row, int current, const MapPoints& markers) const;
    TaskHint describe(const Task& row, bool done, int current, const MapPoints& markers) const;
    TaskHint upcoming(const Task& row, int level) const;
    std::vector<MiniTask> build(const Tasks& tasks, int level, int current, const MapPoints& markers) const;
};
} // namespace ktmcore::gameplay
