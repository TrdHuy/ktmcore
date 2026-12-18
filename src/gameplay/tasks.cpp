#include <ktmcore/gameplay/tasks.hpp>
#include <algorithm>
#include <charconv>

namespace ktmcore::gameplay {
namespace {
std::optional<std::int64_t> integer(std::string_view text) {
    if (text.empty()) return {};
    if (text.front() == '+') {
        text.remove_prefix(1);
        if (text.empty() || text.front() == '-') return {};
    }
    auto end = text.data()+text.size();
    std::int64_t value{};
    auto r = std::from_chars(text.data(),end,value);
    if (r.ptr != end || r.ec != std::errc{}) return {};
    return value;
}
}

void Tasks::start(std::span<const Task> rows, std::span<const ActiveTask> tasks,
                  std::span<const std::pair<int,int>> history) {
    definitions_.clear();
    roots_.clear();
    active.assign(tasks.begin(),tasks.end());
    completed.clear();
    latest.clear();
    for (const auto& row : rows) {
        if (row.prev == -1) roots_.try_emplace(row.category,row.id);
        definitions_[row.id] = row;
    }
    for (auto [category,id] : history) {
        latest.try_emplace(category,id);
        while (auto task = definition(id)) {
            if (!completed.insert(id).second) break;
            id = task->prev;
        }
    }
}

const Task* Tasks::definition(int id) const {
    auto it = definitions_.find(id);
    return it == definitions_.end() ? nullptr : &it->second;
}

const Task* Tasks::next(int category) const {
    auto last = definition(latest.contains(category) ? latest.at(category) : -1);
    return last ? definition(last->next) : nullptr;
}

const ActiveTask* Tasks::by_db(std::int64_t db) const {
    for (auto& task : active) if (task.db == db) return &task;
    return nullptr;
}

const ActiveTask* Tasks::by_id(int id, std::int64_t db) const {
    for (auto& task : active) if (task.id == id && (db < 0 || task.db == db)) return &task;
    return nullptr;
}

bool Tasks::ready(const ActiveTask& task) const {
    auto row = definition(task.id);
    if (!row || row->kind < 0 || row->kind > 12) return false;
    return task.progress >= (row->kind == 0 || row->kind == 8 || row->kind == 9 ? 1 : row->count);
}

std::string Tasks::receive(int command, ActiveTask event) {
    if (command == 125) {
        if (event.db == -1000) return "Túi đồ đã đầy, không thể nhận nhiệm vụ!";
        if (event.db < 0) return "Không thể nhận nhiệm vụ, hãy thử lại sau!";
        if (!by_db(event.db)) active.push_back(event);
    } else if (command == 156 && event.db >= 0) {
        auto it = std::find_if(active.begin(),active.end(),[&](auto& t){ return t.id == event.id; });
        if (it != active.end()) active.erase(it);
        return "Hủy nhiệm vụ thành công!";
    } else if (command == 139) {
        for (auto it = active.begin(); it != active.end(); ++it) {
            if (it->db != event.db) continue;
            auto row = definition(it->id);
            if (!row) break;
            it->progress = event.progress;
            it->fourth = event.fourth;
            it->fifth = event.fifth;
            if (event.progress == -1 || event.progress == -2) {
                active.erase(it);
                if (event.progress == -1) return "Hủy nhiệm vụ thành công!";
                if (latest.contains(row->category)) {
                    latest[row->category] = row->id;
                    completed.insert(row->id);
                }
            }
            break;
        }
    }
    return {};
}

std::uint32_t Tasks::task_color(int id) const {
    auto row = definition(id);
    if (!row) return 0;
    if (row->category == 0) return 0xffff42ffu;
    return row->category == 5 ? 0x61ddffffu : 0x7bff42ffu;
}

std::string Tasks::title(const Task& row) {
    constexpr const char* labels[] = {"[Chính]","[Khác]","[BVĐ]","[Thương hội]","[Hải Tặc]","[Phụ]"};
    auto prefix = row.category >= 0 && row.category < 6 ? labels[row.category] : labels[1];
    return std::string(prefix)+" "+row.title;
}

Goal Tasks::goal(int id, int level) const {
    auto row = definition(id);
    if (!row) return {};
    if (auto task = by_id(id)) return destination(*row,ready(*task));
    auto upcoming = next(0);
    if (!upcoming || upcoming->id != id || level > upcoming->maximum) return {};
    return {Goal::npc,row->source_map,row->source,true};
}

Goal Tasks::destination(const Task& row, bool complete) {
    Goal result{Goal::npc,row.destination_map,row.destination,false,row.kind == 6};
    if (complete) return result;
    switch (row.kind) {
        case 1: case 2: case 7:
            return {row.kind == 7 ? Goal::gather : Goal::monster,row.target_map,row.target};
        case 3: result.id = row.target; break;
        case 4: return {Goal::use,row.target_map,row.destination};
        case 9: case 10: case 11: case 12: return {};
    }
    return result;
}

std::string Tasks::number(std::int64_t value) {
    auto text = std::to_string(value);
    std::string result;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (i && (text.size()-i)%3 == 0) result += '.';
        result += text[i];
    }
    return result;
}

std::string Tasks::money(std::int64_t value) {
    std::string result;
    auto append = [&](std::string part) {
        if (!result.empty()) result += ' ';
        result += part;
    };
    if (value >= 100000000) append(std::to_string(value/100000000)+" Ức");
    if ((value/10000)%10000 > 0) append(std::to_string((value/10000)%10000)+" Vạn");
    if (value%10000 || result.empty()) append(std::to_string(value%10000));
    return result;
}

std::vector<ChainLink> Tasks::chain(int kind) const {
    std::vector<ChainLink> result;
    if (!roots_.contains(kind)) return result;
    std::unordered_set<int> seen;
    auto row = definition(roots_.at(kind));
    while (row && seen.insert(row->id).second) {
        result.push_back({row->id,row->title,completed.contains(row->id)});
        row = definition(row->next);
    }
    return result;
}

std::optional<TaskDetail> Tasks::detail(int id, int level, const QuestItems& items) const {
    auto row = definition(id);
    if (!row) return {};
    TaskDetail view;
    view.id = id;
    view.title = row->title;
    view.text = row->description;
    view.done = completed.contains(id);
    view.range = std::to_string(row->minimum);
    if (row->maximum != -1) view.range += " - "+std::to_string(row->maximum);
    view.eligible = level >= row->minimum && (row->maximum == -1 || level <= row->maximum);
    auto add = [&](std::string label, std::int64_t value, bool experience = false) {
        if (value <= 0) return;
        if (!view.rewards.empty()) view.rewards += ", ";
        view.rewards += label + ": " + (experience ? number(value) : money(value));
    };
    add("Kinh nghiệm",row->experience,true);
    add("Bạc",row->silver);
    add("Bạc khóa",row->bound_silver);
    add("Đồng khóa",row->bound_coins);
    std::string_view rest = row->rewards;
    while (!rest.empty()) {
        auto pos = rest.find('#');
        auto group = rest.substr(0,pos);
        rest.remove_prefix(pos == rest.npos ? rest.size() : pos+1);
        auto comma = group.find(',');
        if (comma == group.npos) continue;
        auto key = integer(group.substr(0,comma));
        group.remove_prefix(comma+1);
        auto quantity = integer(group.substr(0,group.find(',')));
        if (!key || !quantity || !items.contains(*key)) continue;
        auto& item = items.at(*key);
        view.items.push_back({item.name,item.icon,{-1,*key,-1,0,0,*quantity,1,-1},item.series});
    }
    if (auto task = by_id(id); !view.done && task) {
        view.db = task->db;
        view.progress = row->kind == 0 ? "1/1" :
                        std::to_string(task->progress)+"/"+std::to_string(row->count);
    }
    return view;
}

void QuestCasting::queue_quest(int task, int template_id, ActorId unit, int id) {
    quest = task;
    code = template_id;
    monster = selected = unit;
    skill_id = pending = id;
}
void QuestCasting::stop_quest() {
    if (!quest) return;
    if (chasing == skill_id) chasing = -1;
    if (pending == skill_id) pending = -1;
    quest = code = 0;
    monster = skill_id = -1;
}
void QuestCasting::reset() {
    stop_quest();
    Casting::reset();
}
bool QuestCasting::valid_quest(int task, const Goal& goal, const Tasks& tasks, const Population& data) const {
    if (task != quest || selected != monster || goal.type != Goal::monster || goal.id != code) return false;
    auto unit = data.monster(monster);
    if (!unit || unit->code != code || !unit->eligible(data.camp)) return false;
    auto current = tasks.by_id(quest,goal.db.value_or(-1));
    return current && !tasks.ready(*current);
}
void QuestCasting::cancel_input() {
    bool outstanding = waiting;
    reset();
    waiting = outstanding;
}
} // namespace ktmcore::gameplay
