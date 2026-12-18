#include <ktmcore/state/relations.hpp>
#include <algorithm>
#include <cmath>
#include "../protocol/fields.hpp"

namespace ktmcore::state {
namespace {
int64_t tag(const serialization::Object& row,int key,int64_t fallback=0) {
    auto n=protocol::detail::number(row,key);
    return n ? *n : fallback;
}
} // namespace
Allegiance allegiance(const serialization::Object& row) {
    return {Mode(tag(row,10)),tag(row,11),tag(row,6),tag(row,8),tag(row,37),tag(row,51,-1)};
}
Description describe(const serialization::Object& row,std::string school,int64_t element) {
    auto value=protocol::detail::field(row,2);
    auto name=value?std::get_if<std::string>(&value->data):nullptr;
    return {tag(row,1),tag(row,16),tag(row,17),tag(row,24),element,tag(row,5),name?*name:"",std::move(school)};
}
bool camp_enemy(int64_t own,int64_t other,int64_t type) {
    return other!=-1 && own!=other && type!=10;
}
Relation relation(Allegiance a,Allegiance b,bool allowed,bool challenged,bool teammate) {
    using enum Mode;
    if (!allowed) return {};
    if (challenged) return {Kind::enemy,true,true};
    if (a.mode==custom && b.mode==custom)
        return a.camp!=-1 && camp_enemy(a.camp,b.camp) ? Relation{Kind::danger,true,true} : Relation{};
    if (teammate || (a.family>0 && a.family==b.family) || (a.guild>0 && a.guild==b.guild)) return {};
    auto grouped=[](Mode mode){return mode==team || mode==guild;};
    bool foreign=a.server!=b.server;
    bool server_rule=a.mode==server || b.mode==server;
    bool opposing=grouped(a.mode) && grouped(b.mode);
    bool threat=b.mode==moral && a.penalty>0;
    bool punish=a.mode==moral && b.penalty>0;
    // Threat labels and attack permissions have different precedence for server mode.
    Kind label=Kind::neutral;
    if (b.mode==all || (b.mode==server && foreign) || opposing || threat) label=Kind::danger;
    else if (a.mode==all || (server_rule?foreign:punish)) label=Kind::enemy;
    bool enemy=a.mode==all || b.mode==all || (server_rule?foreign:(opposing || threat || punish));
    return {label,enemy,enemy && a.mode!=peace};
}
bool alive(bool dead,int64_t hp,std::optional<int64_t> roster_hp) {
    return !dead && hp>0 && roster_hp.value_or(hp)>0;
}
namespace {
float gap(const Peer& peer,Position hero) {
    auto p=peer.record;
    if (peer.actor && peer.same_record) p={std::trunc(peer.actor->x),std::trunc(peer.actor->y)};
    float x=p.x-std::trunc(hero.x),y=p.y-std::trunc(hero.y);
    return std::sqrt(x*x+y*y);
}
} // namespace

std::vector<Label> Nearby::refresh(Position hero,std::span<const Peer> peers) {
    for (auto& item:slots) {
        if (!item) continue;
        auto found=std::find_if(peers.begin(),peers.end(),[&](const Peer& p){return p.id==item->id;});
        if (found==peers.end() || gap(*found,hero)>1500) item.reset();
    }
    for (auto& peer:peers.first(std::min(peers.size(),slots.size()))) {
        if (std::any_of(slots.begin(),slots.end(),[&](auto& item){return item && item->id==peer.id;})) continue;
        auto empty=std::find(slots.begin(),slots.end(),std::nullopt);
        if (empty==slots.end()) break;
        *empty=Label{peer,peer.actor?peer.relation.kind:Kind::neutral,std::size_t(empty-slots.begin())};
    }
    std::vector<Label> labels;
    for (auto& item:slots) if (item) labels.push_back(*item);
    return labels;
}
std::vector<Rival> closest(Position hero,std::span<const Peer> peers) {
    std::vector<Rival> result;
    for (auto& peer:peers) {
        if (!peer.actor || !peer.relation.enemy) continue;
        auto distance=gap(peer,hero);
        auto next=std::upper_bound(result.begin(),result.end(),distance,
            [](float d,const Rival& r){return d<r.distance;});
        if (next-result.begin()==4) continue;
        result.insert(next,Rival{peer,distance});
        if (result.size()>4) result.pop_back();
    }
    return result;
}
std::optional<Player> nearest_enemy(Position hero,std::span<const Player> players,bool allowed) {
    std::optional<Player> found;
    if (!allowed) return {};
    float best=800;
    for (auto& peer:players) {
        if (!peer.nearby || !peer.alive || !peer.attackable) continue;
        float x=peer.point.x-hero.x,y=peer.point.y-hero.y;
        float distance=std::sqrt(x*x+y*y);
        if (distance<=best && (!found || best-distance>=1)) {
            best=distance;
            found=peer;
        }
    }
    return found;
}
std::optional<Player> candidate(Position hero,std::span<const Player> players,int64_t target,
                                bool allowed,bool training,bool revive) {
    if (!training && !revive) {
        if (auto enemy=nearest_enemy(hero,players,allowed)) return enemy;
    }
    for (auto& peer:players) {
        if (peer.id==target && peer.nearby && peer.alive!=revive &&
            (allowed && peer.attackable)!=revive) return peer;
    }
    return {};
}
} // namespace ktmcore::state
