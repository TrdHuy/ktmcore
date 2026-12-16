#include <ktmcore/gameplay/tracker.hpp>
#include <algorithm>

namespace ktmcore::gameplay {
namespace {
std::string color(const std::string& value, const std::string& hex) {
    return "<color=#"+hex+">"+value+"</color>";
}
std::string location(const std::string& name) {
    return name.empty() ? "" : " ở "+color(name,"3af23e");
}
std::string actor(const std::string& name) { return color("["+name+"]","f2e33a"); }
}

std::string Tracker::place(int code) const {
    if (code < 0) return groups.contains(code) ? groups.at(code).name : "";
    return maps.contains(code) ? maps.at(code) : "";
}

std::string Tracker::props(std::string_view codes) const {
    std::string text;
    while (!codes.empty()) {
        auto at = codes.find(',');
        auto id = Motion::coordinate(codes.substr(0,at));
        if (id && items.contains(*id)) {
            if (!text.empty()) text += ", ";
            text += color("["+items.at(*id).name+"]","fffc2e");
        }
        codes.remove_prefix(at == codes.npos ? codes.size() : at+1);
    }
    return text;
}

std::optional<std::pair<bool,Point>> Tracker::use_target(const Task& row, int current,
                                                        const MapPoints& markers) const {
    std::string_view pos = row.target_position;
    auto at = pos.find('|');
    if (at == pos.npos || pos.find_first_of(" \t\r\n") != pos.npos) return {};
    auto x = Motion::coordinate(pos.substr(0,at)), y = Motion::coordinate(pos.substr(at+1));
    if (!x || !y) return {};
    Point grid{*x,*y};
    bool here = row.destination_map == current;
    if (row.destination_map < 0) {
        auto it = groups.find(row.destination_map);
        if (it == groups.end()) here = false;
        else {
            auto& ids = it->second.maps;
            here = std::find(ids.begin(),ids.end(),current) != ids.end();
        }
    }
    if (here) {
        if (grid.x == -1 || grid.y == -1) {
            if (auto point = markers.lookup(LandmarkKind::npc,row.destination))
                grid = point->truncate().value_or(grid);
        }
        grid = {int(float(grid.x)/20),int(float(grid.y)/20)};
    }
    return std::pair{here,grid};
}

TaskHint Tracker::describe(const Task& row, bool done, int current, const MapPoints& markers) const {
    int kind = row.kind;
    auto name = [&](int id){ return names.contains(id) ? names.at(id) : ""; };
    auto report = name(row.destination), target = name(row.target);
    if (kind != 3 && kind != 4 && report.empty()) return {};
    if ((kind == 1 || kind == 2 || kind == 7) && target.empty()) return {};
    auto dest = place(row.destination_map), area = place(row.target_map);
    auto recipient = actor(report)+location(dest);
    auto supplies = props(row.props);
    auto count = std::to_string(row.count);
    auto quantity = color(count+" cái","2effdc");
    Goal goal{Goal::npc,row.destination_map,row.destination};
    std::string text;
    switch (kind) {
        case 0: case 8:
            text = (kind == 0 ? "Tìm gặp " : "Trả lời câu hỏi của ")+recipient+".";
            break;
        case 1: case 2: case 7:
            if (done) text = (kind == 1 ? "Báo cáo với " : "Đem giao cho ")+recipient;
            else {
                goal = Tasks::destination(row,false);
                if (kind == 1)
                    text = "Tiêu diệt "+color(count,"3af2ec")+" tên "+actor(target)+location(area);
                else if (kind == 2)
                    text = "Tiêu diệt "+actor(target)+location(area)+", đoạt lấy "+quantity+" "+supplies;
                else text = "Thu thập "+quantity+" "+supplies+location(area);
            }
            break;
        case 3: case 4:
            if (done) text = "Báo cáo với "+recipient+(dest.empty() ? "" : ".");
            else if (kind == 3) {
                text = "Mua "+supplies+(target.empty() ? "" : " từ "+actor(target))+location(area)+".";
                if (!target.empty()) goal.id = row.target;
                else goal = area.empty() ? Goal{} : Goal{Goal::map,row.target_map,0};
            } else {
                auto use = use_target(row,current,markers);
                if (!use) return {};
                auto [here,grid] = *use;
                text = "Sử dụng "+color(supplies,"f2e33a");
                goal = {Goal::use,area.empty() ? current : row.target_map,row.destination};
                if (here) {
                    auto label = (area.empty() ? "" : area+" ")+"("+std::to_string(grid.x)+", "+
                                 std::to_string(grid.y)+")";
                    text += " tại "+color("["+label+"]","3af23e")+".";
                    goal.point = Position::from(grid)*20;
                } else text += " ở "+color(area,"3af23e")+".";
            }
            break;
        case 5: case 6:
            goal.local_only = kind == 6;
            text = (kind == 5 ? "Đem "+supplies+" tới cho " : "Nhận "+supplies+" từ ")+recipient+".";
            break;
        case 9: case 10: case 11:
            if (done) text = (kind == 9 ? "Báo cáo kết quả với " : "Báo cáo với ")+recipient;
            else {
                goal = {};
                if (kind == 9) text = "Gia nhập "+color("một môn phái bất kỳ","f2e33a");
                else if (kind == 10) text = "Chế tạo "+quantity+" "+supplies+".";
                else text = "Cường hóa "+supplies+" lên cấp "+color(count,"2effdc")+".";
            }
            break;
        default: return {};
    }
    return {text,goal};
}

TaskHint Tracker::upcoming(const Task& row, int level) const {
    if (!names.contains(row.source) || names.at(row.source).empty() || level > row.maximum) return {};
    auto text = "Nhận nhiệm vụ tại "+actor(names.at(row.source));
    auto where = place(row.source_map);
    if (!where.empty()) text += location(where)+".";
    if (level < row.minimum)
        text += "\n<color=red>Yêu cầu cấp độ "+color(std::to_string(row.minimum),"f2e33a")+".</color>";
    return {text,{Goal::npc,row.source_map,row.source,true}};
}

std::vector<MiniTask> Tracker::build(const Tasks& tasks, int level, int current, const MapPoints& markers) const {
    std::vector<MiniTask> result;
    bool has_main = false;
    for (const auto& task : tasks.active) {
        MiniTask entry{};
        entry.id = task.id;
        entry.db = task.db;
        if (auto row = tasks.definition(task.id)) {
            if (row->category == 0) has_main = true;
            entry.title = Tasks::title(*row);
            entry.done = row->kind == 0 || tasks.ready(task);
            entry.progress = row->kind == 0 ? "1/1" :
                             std::to_string(task.progress)+"/"+std::to_string(row->count);
            if (row->has_locations) entry.hint = describe(*row,entry.done,current,markers);
        } else {
            entry.title = "Unknow Task";
            entry.hint.text = "Task data not found ID = "+std::to_string(task.id);
        }
        result.push_back(std::move(entry));
    }
    if (auto row = tasks.next(0); !has_main && row)
        result.push_back({row->id,-1,false,"Tiếp theo: "+Tasks::title(*row),{},upcoming(*row,level)});
    std::reverse(result.begin(),result.end());
    return result;
}
} // namespace ktmcore::gameplay
