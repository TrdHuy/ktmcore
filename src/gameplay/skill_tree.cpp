#include <ktmcore/gameplay/skill_tree.hpp>
#include <algorithm>
#include <bit>

namespace ktmcore::gameplay {
namespace {
// RequireLevel is the only key in the source List.Sort. Equal levels are
// observable because row indices are also used for assigning skill points.
// Follow the reference partitioning and insertion threshold on all platforms.
void heap_rows(std::span<TreeRow> rows) {
    auto sink = [&](std::size_t index, std::size_t count) {
        while (index < count/2) {
            auto child = index*2+1;
            if (child+1 < count && rows[child].requirement < rows[child+1].requirement) ++child;
            if (rows[index].requirement >= rows[child].requirement) break;
            std::swap(rows[index],rows[child]);
            index = child;
        }
    };
    for (auto i = rows.size()/2; i; --i) sink(i-1,rows.size());
    for (auto n = rows.size(); n > 1; --n) {
        std::swap(rows.front(),rows[n-1]);
        sink(0,n-1);
    }
}
void sort_rows(std::span<TreeRow> rows, unsigned depth) {
    auto compare = [&](std::size_t a, std::size_t b) {
        if (rows[a].requirement > rows[b].requirement) std::swap(rows[a],rows[b]);
    };
    while (rows.size() > 16) {
        if (!depth) return heap_rows(rows);
        --depth;
        auto last = rows.size()-1;
        auto middle = last/2;
        compare(0,middle);
        compare(0,last);
        compare(middle,last);
        int pivot = rows[middle].requirement;
        std::swap(rows[middle],rows[last-1]);
        std::size_t left = 0, right = last-1;
        for (;;) {
            do { ++left; } while (rows[left].requirement < pivot);
            do { --right; } while (rows[right].requirement > pivot);
            if (left >= right) break;
            std::swap(rows[left],rows[right]);
        }
        if (left != last-1) std::swap(rows[left],rows[last-1]);
        sort_rows(rows.subspan(left+1),depth);
        rows = rows.first(left);
    }
    if (rows.size() == 3) {
        compare(0,1);
        compare(0,2);
        compare(1,2);
        return;
    }
    for (std::size_t i = 1; i < rows.size(); ++i)
        for (auto j = i; j > 0 && rows[j-1].requirement > rows[j].requirement; --j)
            std::swap(rows[j-1],rows[j]);
}

std::string tinted(const std::string& value, std::string_view color) {
    return "<color=#" + std::string(color) + ">" + value + "</color>";
}
std::string element_text(int element) {
    constexpr const char* names[] = {"Vô","Kim","Mộc","Thủy","Hỏa","Thổ"};
    constexpr const char* colors[] = {"cccccc","ffe552","77ff33","61d7ff","ff4242","debba0"};
    if (element < 0 || element > 5) element = 0;
    return tinted(names[element],colors[element]);
}
}

bool SkillTree::needs_refresh(std::uint64_t generation, int branch, int available) const {
    return groups.empty() || generation != generation_ || route != branch || points != available;
}

void SkillTree::load_rows(const Faction* faction, int branch, int level, int available,
                          std::span<const Learned> learned, const Spells& book, int basic,
                          std::uint64_t generation) {
    generation_ = generation;
    route = branch;
    points = available;
    source_.assign(learned.begin(),learned.end());
    groups = {{0,"Chung",{}}};
    if (faction) {
        for (auto& sub : faction->branches) groups.push_back({sub.id,sub.name,{}});
        for (const auto& saved : learned) {
            int id = saved.id;
            auto def = book.skill(id);
            if (!def) continue;
            int cap = std::min(def->maximum,level-def->requirement+1);
            TreeRow entry{id,def->requirement,saved.level,saved.bonus,cap,saved.allowed,
                          def->name,def->icon,def->short_desc};
            bool common = true;
            for (std::size_t i = 0; i < faction->branches.size(); ++i) {
                auto& ids = faction->branches[i].skills;
                if (std::find(ids.begin(),ids.end(),id) == ids.end()) continue;
                common = false;
                groups[i+1].rows.push_back(entry);
            }
            if (common) groups.front().rows.push_back(std::move(entry));
        }
        for (auto& group : groups) {
            sort_rows(group.rows,2*unsigned(std::bit_width(group.rows.size())));
            // The original skill box filter runs after sorting each complete group.
            std::erase_if(group.rows,[basic](auto& row) {
                return row.id >= 1 && row.id <= 9 && row.id != std::max(1,basic);
            });
        }
    }
    choose(0);
}

void SkillTree::choose(std::size_t index) {
    if (index >= groups.size()) return;
    selected = index;
    remaining = points;
    edited_.clear();
    added_.clear();
}

bool SkillTree::editable(const TreeRow& row) const {
    return selected > 0 && selected < groups.size() && row.allowed &&
           (route == 0 || route == groups[selected].id);
}

void SkillTree::adjust(std::size_t index, int delta) {
    if (selected >= groups.size() || index >= groups[selected].rows.size() ||
        (delta != -1 && delta != 1)) return;
    auto& row = groups[selected].rows[index];
    auto it = std::find_if(added_.begin(),added_.end(),[&](auto& x){ return x.first == row.id; });
    auto value = (it == added_.end() ? 0 : it->second)+delta;
    if (!editable(row) || remaining < delta || value < 0 || row.level+value > row.maximum) return;
    edited_.insert(row.id);
    if (!value) added_.erase(it);
    else if (it == added_.end()) added_.emplace_back(row.id,value);
    else it->second = value;
    remaining -= delta;
}

std::optional<Allocation> SkillTree::order() const {
    if (added_.empty()) return {};
    return Allocation{groups[selected].id,added_};
}

std::vector<TreeButton> SkillTree::view() const {
    std::vector<TreeButton> result;
    if (selected >= groups.size()) return result;
    for (const auto& row : groups[selected].rows) {
        auto it = std::find_if(added_.begin(),added_.end(),[&](auto& x){ return x.first == row.id; });
        int total = row.level + (it != added_.end() ? it->second : 0);
        auto text = row.level > 0 || edited_.contains(row.id) ? std::to_string(total) : "Chưa học";
        result.push_back({row,total,std::move(text),row.level > 0,it != added_.end(),
                          editable(row) && row.maximum > 0,editable(row) && remaining > 0 && total < row.maximum});
    }
    return result;
}

std::optional<SkillCard> SkillTree::details(std::size_t index, const Spells& book,
                                             const std::unordered_map<int,Faction>& factions,
                                             int faction) const {
    if (selected >= groups.size() || index >= groups[selected].rows.size()) return {};
    auto& row = groups[selected].rows[index];
    auto skill = book.skill(row.id);
    if (!skill) return {};
    SkillCard card{row.id,row.name,row.icon,row.summary,{},book.support(source_,faction,route)};
    auto& lines = card.lines;
    lines.push_back({skill->description,"b8f2ff"});
    lines.push_back({""});
    if (skill->element) lines.push_back({"Ngũ hành: "+element_text(skill->element)});
    if (skill->weapon) lines.push_back({"Vũ khí: "+tinted(weapon_name(skill->weapon),"ffd70f")});
    if (skill->horse_limit) lines.push_back({"Không thể thi triển khi cưỡi"});
    if (skill->faction && factions.contains(skill->faction)) {
        auto& school = factions.at(skill->faction);
        constexpr const char* colors[] = {"ffffff","ffff1a","00ff00","8abdff","ffac47","c8bcbc"};
        auto color = colors[std::clamp(school.element,0,5)];
        if (skill->faction != faction) lines.push_back({"Yêu cầu môn phái: "+school.name,"ff0000"});
        else if (!skill->route) lines.push_back({"Yêu cầu môn phái: "+tinted(school.name,color)});
        else for (auto& branch : school.branches) {
            if (branch.id != skill->route) continue;
            if (branch.id != route) lines.push_back({"Yêu cầu hệ phái: "+branch.name,"ff0000"});
            else lines.push_back({"Yêu cầu hệ phái: "+tinted(branch.name,color)});
            break;
        }
    }
    if (lines.size() > 2) lines.push_back({""});
    auto level_text = [&](std::string caption, int level) {
        auto range = std::to_string(level)+"/"+std::to_string(skill->maximum);
        lines.push_back({caption+": "+tinted(range,"ffdd00"),"3dfff5"});
    };
    auto section = [&](int level) {
        lines.push_back({"","ffffff",level,book.display_properties(row.id,level,card.support)});
    };
    if (row.level >= 0) {
        int level = row.level+row.bonus;
        int first = row.level ? level : 1;
        level_text(row.level ? "Cấp hiện tại" : "Cấp học",first);
        if (row.level > 0 && row.level >= skill->maximum)
            lines.push_back({"Đã đạt cấp cao nhất","ff0f0f"});
        section(first);
        if (row.level > 0 && level < skill->maximum) {
            lines.push_back({""});
            level_text("Cấp kế tiếp",level+1);
            if (skill->radius > 0)
                lines.push_back({"Cự ly thi triển: "+tinted(std::to_string(skill->radius),"ffff1a"),"3d9eff"});
            section(level+1);
        }
    }
    return card;
}
} // namespace ktmcore::gameplay
