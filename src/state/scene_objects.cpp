#include <ktmcore/state/scene_objects.hpp>
#include <algorithm>
namespace ktmcore::state {
void SceneObjects::Table::clear() {
    // An in-progress pass retains its snapshot and budget across scene changes.
    records.clear();
    insertion.clear();
    positions.clear();
    slots.clear();
    vacant.clear();
}
Keys SceneObjects::Table::ordered() const {
    Keys result;
    result.reserve(positions.size());
    for (auto id:slots) if (id) result.push_back(*id);
    return result;
}
void SceneObjects::add(Group kind,int64_t id,Record row) {
    auto& table=groups.at(unsigned(kind));
    if (!table.records.insert_or_assign(id,std::move(row)).second) return;
    table.insertion.push_back(id);
    if (table.vacant.empty()) {
        table.positions[id]=table.slots.size();
        table.slots.push_back(id);
    } else {
        auto pos=table.vacant.back();
        table.vacant.pop_back();
        table.slots[pos]=id;
        table.positions[id]=pos;
    }
}
void SceneObjects::remove(Group kind,int64_t id) {
    auto& table=groups.at(unsigned(kind));
    auto it=table.positions.find(id);
    if (it==table.positions.end()) return;
    table.slots[it->second].reset();
    table.vacant.push_back(it->second);
    table.positions.erase(it);
    table.records.erase(id);
    std::erase(table.insertion,id);
}
void SceneObjects::clear() {
    for (auto& table:groups) table.clear();
}
void SceneObjects::bind(Group kind,const Records& rows,const Keys& order) {
    groups.at(unsigned(kind)).clear();
    sync(kind,rows,order);
}
void SceneObjects::sync(Group kind,const Records& rows,const Keys& order) {
    auto old=groups.at(unsigned(kind)).insertion;
    for (auto id:old) if (!rows.contains(id)) remove(kind,id);
    for (auto id:order) if (auto it=rows.find(id);it!=rows.end()) add(kind,id,it->second);
}
Record SceneObjects::find(int64_t id,bool sprite_only) const {
    for (unsigned index=0;index<groups.size();++index) {
        auto& table=groups[index];
        auto it=table.records.find(id);
        if (it==table.records.end()) continue;
        if (sprite_only && (Group(index)==Group::portal || Group(index)==Group::drop)) return {};
        return it->second;
    }
    return {};
}
std::vector<Record> SceneObjects::entries(std::optional<Group> kind) const {
    std::vector<Record> rows;
    for (unsigned i=0;i<groups.size();++i) {
        if (kind && Group(i)!=*kind) continue;
        auto& table=groups[i];
        for (auto id:table.ordered()) rows.push_back(table.records.at(id));
    }
    return rows;
}
std::vector<Record> SceneObjects::find_objects(Family family) const {
    std::vector<Record> result;
    for (unsigned i=0;i<groups.size();++i) {
        auto kind = Group(i);
        if (family==Family::goods && kind!=Group::drop) continue;
        if (family==Family::teleport && kind!=Group::portal) continue;
        if (family==Family::sprite && (kind==Group::drop || kind==Group::portal)) continue;
        const auto& table = groups[i];
        const auto order = table.ordered();
        if (order.empty() || (family!=Family::any && !table.records.at(order.front()))) continue;
        for (auto id : order) if (auto row=table.records.at(id)) result.push_back(row);
    }
    return result;
}
std::vector<Record> SceneObjects::frame(Group kind) {
    if (kind==Group::gather || kind==Group::area || kind==Group::portal) return {};
    std::vector<Record> rows;
    auto& table=groups.at(unsigned(kind));
    auto limit=(kind==Group::leader || kind==Group::drop)?1u:5u;
    if (table.keys.empty()) {
        if (table.records.empty()) return rows;
        table.keys=table.ordered();
        table.index=0;
    }
    while (table.index<table.keys.size()) {
        if (table.used>limit) { table.used=0; return rows; }
        auto id=table.keys[table.index++];
        auto it=table.records.find(id);
        if (it==table.records.end()) continue;
        if (!it->second) { remove(kind,id); continue; }
        rows.push_back(it->second);
        ++table.used;
    }
    table.keys.clear();
    return rows;
}
} // namespace ktmcore::state
