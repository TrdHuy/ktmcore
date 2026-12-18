#include <ktmcore/gameplay/spells.hpp>
#include <algorithm>
#include <unordered_set>

namespace ktmcore::gameplay {
namespace {
int wrap_add(int a, int b) { return std::int32_t(std::uint32_t(a)+std::uint32_t(b)); }
bool matches(int weapon, const School& school) {
    if (!weapon) return true;
    if (school.category) return *school.category == weapon;
    return school.equipped || weapon == 11;
}
Modifier evaluate(const std::array<std::optional<Column>,3>& columns, int level) {
    Modifier result;
    for (std::size_t i = 0; i < columns.size(); ++i) {
        auto& column = columns[i];
        if (column && level >= column->first) {
            result.values[i] = column->values[level-1];
            result.types[i] = column->type;
        }
    }
    return result;
}
}

int Learned::effective() const { return level > 0 ? wrap_add(level,bonus)&255 : 0; }

std::string weapon_name(int weapon) {
    switch (weapon) {
        case 11: return "Triền thủ";
        case 12: return "Kiếm";
        case 13: return "Đao";
        case 14: return "Côn";
        case 15: return "Thương";
        case 16: return "Chùy";
        case 22: return "Phi đao";
        case 23: return "Tụ tiễn";
        default: return {};
    }
}

bool Skill::usable(const School& school) const {
    if (type == 3 || (id >= 1 && id <= 9 && !matches(weapon,school))) return false;
    return !faction || (faction == school.faction && (!route || route == school.route));
}

bool Skill::needs_target() const {
    return !no_target && type != 4 && (type == 5 || target == "enemy" ||
                                      target == "ally" || target == "revivable");
}

std::string Skill::validate(const School& school) const {
    if (type == 3) return "Kỹ năng này không thể sử dụng!";
    if (!matches(weapon,school))
        return std::string("Kỹ năng này yêu cầu vũ khí ") +
               (weapon == 11 ? "tay không hoặc " : "") + weapon_name(weapon) + "!";
    if (faction && faction != school.faction) return "Môn phái không thích hợp!";
    if (faction && route && route != school.route) return "Hệ phái không phù hợp!";
    return {};
}

const Learned* learned_skill(std::span<const Learned> learned, int id) {
    auto it = std::find_if(learned.begin(), learned.end(),[&](auto& row){ return row.id == id; });
    return it == learned.end() ? nullptr : &*it;
}

bool cooling(std::span<const Learned> learned, int id, std::int64_t now) {
    auto row = learned_skill(learned,id);
    return row && double(row->cooldown) - double(now) + double(row->start) > 0;
}

const Skill* Spells::skill(int id) const {
    auto it = skills.find(id);
    return it == skills.end() ? nullptr : &it->second;
}

Properties Spells::properties(int id, int level) const {
    auto def = skill(id);
    if (!def || !curves.contains(def->curve)) return {};
    return at_level(curves.at(def->curve),level);
}

Properties Spells::enchant(int id, int target, int level) const {
    auto it = related.find(id);
    if (it == related.end() || !it->second.contains(target)) return {};
    return at_level(it->second.at(target),level);
}

std::optional<AutomaticSkill> Spells::automatic(int id, int level) const {
    if (level < 1 || level > 100 || !triggers.contains(id)) return {};
    return triggers.at(id)[level-1];
}

Properties Spells::at_level(const Curve& effects, int level) {
    Properties result;
    if (level >= 1 && level <= 100)
        for (auto& [key, columns] : effects) result.emplace(key,evaluate(columns,level));
    return result;
}

std::unordered_map<int,SkillBonus> Spells::support(std::span<const Learned> learned,
                                                    int faction, int route) const {
    std::unordered_map<int,SkillBonus> result;
    for (const auto& row : learned) {
        int level = row.effective();
        auto def = skill(row.id);
        if (level < 1 || level > 100 || !def || (def->faction && def->faction != faction) ||
            (def->route && def->route != route)) continue;
        auto curve = curves.find(def->curve);
        if (curve == curves.end()) continue;
        for (int key : {221,1793,1794,1795,1796,1797,1798}) {
            auto it = curve->second.find(key);
            if (it == curve->second.end()) continue;
            auto values = evaluate(it->second, level).values;
            if (key == 221) {
                auto group = related.find(values[0]);
                if (values[1] > 0 && group != related.end()) {
                    for (auto& [target, properties] : group->second) {
                        auto& bonus = result[target];
                        auto order = enchant_order.find(values[0]);
                        if (order != enchant_order.end() && order->second.contains(target)) {
                            for (int key_id : order->second.at(target))
                                if (!bonus.props.contains(key_id)) bonus.order.push_back(key_id);
                        }
                        merge_values(bonus.props,at_level(properties,values[1]));
                    }
                }
            } else {
                int& damage = result[values[0]].damage;
                damage = wrap_add(damage,values[1]);
            }
        }
    }
    return result;
}

Properties Spells::display_properties(int id, int level, const SkillSupport& support) const {
    auto result = properties(id,level);
    if (auto it = support.find(id); it != support.end()) merge_values(result,it->second.props);
    return result;
}

void Spells::merge_values(Properties& base, const Properties& extra) {
    for (auto& [key, value] : extra) {
        auto [it, inserted] = base.try_emplace(key,value);
        if (!inserted) {
            auto& values = it->second.values;
            for (std::size_t i = 0; i < values.size(); ++i)
                values[i] = wrap_add(values[i],value.values[i]);
        }
    }
}

std::string Spells::resources(const Skill& def, int level,
                              const std::array<std::int64_t,3>& bars) const {
    auto curve = curves.find(def.curve);
    if (level < 1 || level > 100 || curve == curves.end() || !curve->second.contains(1281)) return {};
    int kind = def.cost_type;
    if (kind < 0 || kind > 2) return "Dữ liệu kỹ năng bị lỗi!";
    auto cost = evaluate(curve->second.at(1281),level);
    constexpr const char* shortage[] = {"Sinh lực không đủ!","Nội lực không đủ!","Thể lực không đủ!"};
    if (bars[kind] < cost.values[0]) return shortage[kind];
    return {};
}

namespace automation {
int crystal_level(ItemId id) {
    if (id >= 183 && id <= 194) return int(id-182);
    if (id >= 385 && id <= 396) return int(id-384);
    return 0;
}

bool crystal_allowed(ItemId id, int minimum) {
    auto grade = crystal_level(id);
    return grade > 0 && grade >= minimum;
}

std::vector<int> selections(std::span<const int> ids, std::span<const Learned> learned,
                            const Spells& book) {
    std::vector<int> result;
    for (int id : ids) {
        auto row = learned_skill(learned,id);
        auto def = book.skill(id);
        result.push_back(def && row && row->effective() > 0 && def->type != 3 && !def->aura ? id : -1);
    }
    return result;
}

std::vector<int> applied(std::span<const int> ids, const Spells& book) {
    std::vector<int> result;
    for (int id : ids.first(std::min<std::size_t>(5,ids.size())))
        result.push_back(book.skill(id) ? id : -1);
    return result;
}

Picker choices(std::span<const Learned> learned, const Spells& book, const School& school,
               const Products& items, std::span<const MedicineChoice> directory,
               Goods goods, const SavedChoices* saved) {
    Picker result;
    for (auto& row : learned) {
        auto def = book.skill(row.id);
        if (row.level > 0 && def && !def->aura && def->usable(school))
            result.skills.push_back({row.id,def->name,def->icon});
    }
    std::unordered_set<ItemId> owned;
    for (auto& row : goods) if (row.count > 0) owned.insert(row.id);
    auto medicine = [&](ItemId id) { return Pick{id,items.at(id).name,items.at(id).icon}; };
    for (auto& row : directory) {
        if (!owned.contains(row.id) || !items.contains(row.id)) continue;
        if (row.hp) result.hp.push_back(medicine(row.id));
        if (row.mp) result.mp.push_back(medicine(row.id));
    }
    if (saved) {
        for (const auto* list : {&saved->training,&saved->duel}) {
            for (std::size_t i = 0; i < list->size() && i < 5; ++i) {
                int id = (*list)[i];
                if (auto def = book.skill(id)) result.saved_skills[id] = {id,def->name,def->icon};
            }
        }
        if (items.contains(saved->hp)) result.saved_hp[saved->hp] = medicine(saved->hp);
        if (items.contains(saved->mp)) result.saved_mp[saved->mp] = medicine(saved->mp);
    }
    return result;
}
} // namespace automation
} // namespace ktmcore::gameplay
