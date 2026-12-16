#include <ktmcore/state/scene.hpp>
#include "../protocol/fields.hpp"
#include <cmath>

namespace ktmcore::state {
using namespace serialization;
using protocol::detail::field;
using protocol::detail::number;
namespace {
template<class T>
const T* get(const Object& row,int key) {
    auto v=field(row,key);
    return v?std::get_if<T>(&v->data):nullptr;
}
int64_t n(const Object& row,int key) {
    auto value=number(row,key);
    return value ? *value : 0;
}
} // namespace
Object sit(int64_t x,int64_t y,int64_t direction,int64_t now) {
    return {{1,{direction}},{2,{x}},{3,{y}},{4,{int64_t{8}}},{5,{now}}};
}
std::optional<Posture> posture(int command,const Object& row,Character& state,const Population& pop) {
    if (!number(row,1)) return {};
    auto id=n(row,1);
    auto actor=state.actor(id);
    bool blink=command==45016;
    bool flying=blink || command==45020;
    if (!actor && (!blink || !pop.monsters.contains(id))) return {};
    if (flying) {
        auto duration=get<double>(row,4);
        if (!duration || !std::isfinite(*duration)) return {};
        if (!blink && actor && !actor->fields.empty()) {
            actor->set(13,n(row,2));
            actor->set(14,n(row,3));
        }
        return Posture{id,n(row,2),n(row,3),n(row,5),0,true,blink,!actor,*duration};
    }
    auto action=n(row,5);
    if (command!=50007 || (action!=2 && action!=3 && action!=8)) return {};
    return Posture{id,n(row,3),n(row,4),n(row,2),action,false,false,false,0};
}
std::vector<Mark> marks(const Object& row) {
    std::vector<Mark> out;
    if (auto list=get<List>(row,1)) {
        for (auto& value:*list) {
            auto item=std::get_if<Object>(&value.data);
            if (!item || n(*item,3)<=0) continue;
            auto duration=get<double>(*item,4);
            if (duration && std::isfinite(*duration))
                out.push_back({n(*item,1),n(*item,2),n(*item,3),*duration});
        }
    }
    return out;
}
std::vector<std::pair<int64_t,int64_t>> positions(std::string_view name,const Object& row) {
    static const std::map<std::string_view,int> first={
        {"c2_g_sprite_change_action",2},{"c2_g_use_skill",4},{"g2_c_bullet_explode",3},
        {"g2_c_create_bullet",3},{"g2_c_show_debug_object",1},{"g2_c_sprite_change_action",3},
        {"g2_c_use_skill",4},{"g2_c_use_skill_result",2},{"monster_realive_data",2},
        {"scmap_change",4},{"sprite_move_data",2},{"sprite_notify_other_move_data",2},
        {"sprite_position_data",3},{"sprite_stop_move",2},{"trap_role",3}};
    auto it=first.find(name);
    if (it==first.end()) return {};
    int tag=it->second;
    std::vector<std::pair<int64_t,int64_t>> out{{n(row,tag),n(row,tag+1)}};
    if (name=="g2_c_create_bullet" || name=="sprite_move_data" || name=="sprite_notify_other_move_data")
        out.emplace_back(n(row,tag+2),n(row,tag+3));
    return out;
}
std::pair<int,int> reputation(int64_t value) { return {int(value/100),int(value%100)}; }
std::optional<std::size_t> members(const Object& row) {
    if (auto list=get<List>(row,3)) return list->size();
    return {};
}
std::string creator(const Object& row) {
    if (auto author=get<Object>(row,14)) {
        if (auto name=get<std::string>(*author,3)) return *name;
    }
    return {};
}
std::optional<Query> lookup(std::string_view action,int64_t role,std::u32string_view name,int64_t type,int64_t page) {
    using std::to_string;
    if (action=="rank") return Query{50076,to_string(role)+":"+to_string(type)+":"+to_string(page)};
    if (action=="find") {
        std::string text;
        for (auto ch:name) {
            if (ch<128) text.push_back(char(ch));
            else text.append(ch>65535?"??":"?");
        }
        return Query{50065,text};
    }
    if (action=="location") return Query{50066,to_string(role)};
    if (action=="info") return Query{50099,to_string(role)};
    if (action=="equipment") return Query{111,to_string(role)};
    return {};
}
bool people(int cmd,const Object& row) {
    if (cmd==111) return n(row,1)>0;
    if (cmd==50066 || cmd==50099) return field(row,2);
    return cmd==50065 || cmd==50076;
}
} // namespace ktmcore::state
