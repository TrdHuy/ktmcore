#include <ktmcore/gameplay/inspection.hpp>
#include <algorithm>

namespace ktmcore::gameplay {
namespace {
using namespace serialization;
template<class T>
const T* field(const Object& row, int tag) {
    for (auto& [key,value] : row) if (key == tag) return std::get_if<T>(&value.data);
    return nullptr;
}
std::int64_t number(const Object& row, int tag) {
    auto found = field<std::int64_t>(row,tag);
    return found ? *found : 0;
}
std::string text(const Object& row, int tag) {
    auto found = field<std::string>(row,tag);
    return found ? *found : "";
}
BagItem piece(const Object& row) {
    BagItem bag;
    bag.item = {number(row,1),number(row,2),number(row,3),number(row,4),number(row,7),
                number(row,9),number(row,10),number(row,11)};
    bag.indexed = field<std::int64_t>(row,11) != nullptr;
    bag.started = text(row,5);
    bag.expires = text(row,6);
    bag.bag_name = text(row,8);
    bag.strong = number(row,12);
    bag.series = number(row,13);
    bag.has_params = field<Object>(row,14) != nullptr;
    if (auto params = field<Object>(row,14))
        for (auto& [key,value] : *params)
            if (auto data = std::get_if<std::string>(&value.data)) bag.params[key] = *data;
    return bag;
}
void appearance(Inspection& card, const RoleVisuals& visuals) {
    if (visuals.glow && card.gear.contains(3)) {
        auto& row = card.gear.at(3);
        auto art = visuals.items.find(row.item.id);
        if (art != visuals.items.end())
            card.glow = {art->second.category,row.series,std::clamp<std::int64_t>(row.item.forge,0,16)};
    }
    if (visuals.parts.empty()) return;
    constexpr std::array positions{1,3,0,15};
    constexpr std::array labels{"Armor","Weapon","Head","Mantle"};
    for (std::size_t i = 0; i < positions.size(); ++i) {
        auto& layer = card.skin[labels[i]];
        auto table = visuals.parts.find(std::string(card.male ? "Male" : "Female")+labels[i]);
        if (table == visuals.parts.end()) continue;
        auto found = card.gear.find(positions[i]);
        auto art = visuals.items.find(found == card.gear.end() ? -1 : found->second.item.id);
        int code = art == visuals.items.end() ? -1 : (card.male ? art->second.male : art->second.female);
        auto& map = table->second;
        if (map.contains(code)) layer = map.at(code);
        else if (i < 3 && map.contains(0)) layer = map.at(0);
    }
    card.skin["Rider"] = "";
}
}

ProfileState ProfileState::snapshot(ProfileState role, BagRows rows, bool reserve) {
    role.reserve = reserve;
    role.wealth /= 10000;
    role.gear.clear();
    int base = reserve ? 100 : 0;
    for (auto& row : rows)
        if (row.item.slot >= base && row.item.slot < base+17)
            role.gear[int(row.item.slot)-base] = row;
    return role;
}

std::optional<Inspection> Inspection::build(int code, const serialization::Object& row, const RoleVisuals& visuals) {
    if (code != 50099 && code != 111) return {};
    Inspection card;
    bool full = card.full = code == 111;
    card.id = number(row,full ? 1 : 2);
    if (card.id <= 0) return {};
    card.name = text(row,full ? 2 : 3);
    card.male = number(row,full ? 3 : 4) == 0;
    card.level = number(row,full ? 5 : 7);
    auto portrait = number(row,full ? 24 : 25);
    if (visuals.portraits.contains(portrait)) card.portrait = visuals.portraits.at(portrait);
    auto school = visuals.schools.find(number(row,full ? 4 : 5));
    if (full) card.element = "Vô";
    if (school != visuals.schools.end()) {
        card.school = school->second.name;
        int element = school->second.element;
        if (full && visuals.elements.contains(element)) card.element = visuals.elements.at(element);
        constexpr std::array colors{"ffffff","ffff1a","00ff00","8abdff","ffac47","c8bcbc"};
        if ((!full || visuals.elements.contains(element)) && element >= 1 && element <= 5)
            card.color = colors[std::size_t(element)];
    }
    if (!full) {
        card.guild = text(row,36);
        card.family = text(row,39);
        return card;
    }
    if (auto goods = field<serialization::List>(row,27)) {
        for (auto& value : *goods) {
            auto item = std::get_if<serialization::Object>(&value.data);
            if (!item) continue;
            auto index = number(*item,3);
            if (index >= 0 && index < 17) card.gear[int(index)] = piece(*item);
        }
    }
    appearance(card,visuals);
    return card;
}
std::optional<Inspection> Inspection::profile(const ProfileState& state, const RoleVisuals& visuals, int sex) {
    serialization::Object data{{1,{state.id}},{2,{state.name}},{3,{std::int64_t(sex)}},
                               {4,{state.faction}},{5,{state.level}}};
    auto card = build(111,data,visuals);
    if (card) {
        card->gear = state.gear;
        appearance(*card,visuals);
    }
    return card;
}
void Inspection::prepare(const BagCatalog& items, bool own) {
    slots.clear();
    if (!full) return;
    for (auto& [index,row] : gear) {
        auto& item = row.item;
        if (!items.contains(item.id)) continue;
        Cell cell{row};
        if (own) {
            protocol::ItemCheck key{item.db,item.id,item.count,item.binding,item.index,
                                   protocol::Worn{id,item.slot,item.site},{}};
            cell.actions.push_back({Action::unequip,"Tháo xuống",key});
            cell.actions.push_back({Action::share,"Quảng bá",key});
        }
        slots[index] = std::move(cell);
    }
}
std::vector<Inspection::Readiness> Inspection::preview(std::span<const Pose> poses, int category, double star_alpha) {
    if (poses.empty() || !(star_alpha > 0)) return {};
    bool both = category == 11 || category == 16 || category == 22 || category == 23;
    std::map<int,double> starts;
    std::vector<Readiness> result;
    for (auto& frame : poses) {
        double time = .2+double(result.size())*.5/double(poses.size());
        auto& layers = result.emplace_back();
        for (std::size_t i = 0; i < frame.size(); ++i) {
            auto layer = frame[i];
            if (!layer.drawable || !(layer.side == 9 || (layer.side == 8 && both))) continue;
            layers[i] = starts.try_emplace(layer.side,time).first->second;
        }
    }
    if (starts.empty()) result.clear();
    return result;
}
} // namespace ktmcore::gameplay
