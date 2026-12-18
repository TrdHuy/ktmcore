#include <ktmcore/state/crowd.hpp>
#include <cmath>
#include <numbers>

namespace ktmcore::state {
int64_t Crowd::facing(Position hero,Position origin) {
    float radians=float(std::atan2(double(hero.y-origin.y),double(hero.x-origin.x)));
    float degrees=radians*(180.f/std::numbers::pi_v<float>);
    if (degrees<0) degrees+=360.f;
    return (14-int(std::floor((degrees+22.5)/45.0)))%8;
}
void Crowd::restore(bool playing,std::uint64_t serial,std::string request,std::set<std::string> loaded,
                    std::set<std::string> missing,std::map<ActorKey,std::string> previous) {
    live=playing;
    generation=serial;
    pending=std::move(request);
    clips=std::move(loaded);
    unavailable=std::move(missing);
    last=std::move(previous);
}
void Crowd::reset(bool playing) {
    ++generation;
    live=playing;
    turns.clear();
    residents.clear();
    clips.clear();
    unavailable.clear();
    pending.clear();
    last.clear();
}
void Crowd::replace(const std::vector<Unit>& units) {
    if (!live) return;
    residents.clear();
    for (auto& unit:units) if (unit.kind==UnitKind::npc)
        residents.emplace(unit.id,Position{float(unit.x),float(unit.y)});
}
void Crowd::turn_for(int64_t id,int64_t direction,int64_t now,int64_t delay) {
    turns[id]={int64_t(std::uint64_t(now)+std::uint64_t(delay)),direction,0};
}
void Crowd::watch(int64_t id,Position hero,int64_t now,double duration) {
    turns[id]={now,0,duration};
    orient_one(id,hero,now);
}
void Crowd::orient(Position hero,int64_t now) {
    for (auto it=turns.begin();it!=turns.end();) {
        auto id=it->first;
        ++it;
        orient_one(id,hero,now);
    }
}
void Crowd::orient_one(int64_t id,Position hero,int64_t now) {
    auto& turn=turns.at(id);
    auto it=residents.find(id);
    if (it==residents.end()) { turns.erase(id); return; }
    if (now<turn.next) return;
    if (turn.elapsed>=turn.duration) { turns.erase(id); return; }
    turn.next=int64_t(std::uint64_t(now)+200);
    turn.elapsed+=0.2f;
    turn.direction=facing(hero,it->second);
}
int64_t Crowd::heading(const Unit& unit) const {
    auto it=turns.find(unit.id);
    auto direction=unit.kind==UnitKind::npc && it!=turns.end()?it->second.direction:unit.direction;
    return direction==-1?0:direction;
}
void Crowd::retire(ActorKey actor) {
    last.erase(actor);
    if (actor.kind==UnitKind::npc) turns.erase(actor.id);
}
std::optional<ClipRequest> Crowd::next(std::span<const Visible> items) {
    if (!live || !pending.empty()) return {};
    std::set<std::string> keep;
    std::map<ActorKey,std::string> active;
    for (auto& item:items) {
        if (item.hidden) continue;
        keep.insert(item.clip);
        if (clips.contains(item.clip)) active[item.actor]=item.clip;
        else {
            if (auto it=last.find(item.actor);it!=last.end()) {
                active[item.actor]=it->second;
                keep.insert(it->second);
            }
            if (pending.empty() && !unavailable.contains(item.clip)) pending=item.clip;
        }
    }
    last.swap(active);
    std::erase_if(clips,[&](auto& key){return !keep.contains(key);});
    if (pending.empty()) return {};
    return ClipRequest{pending,generation};
}
bool Crowd::complete(const ClipRequest& request,bool loaded) {
    if (request.generation!=generation || request.clip!=pending || pending.empty()) return false;
    (loaded?clips:unavailable).insert(pending);
    pending.clear();
    return true;
}
std::string Crowd::previous(ActorKey actor) const {
    auto it=last.find(actor);
    return it==last.end()?"":it->second;
}
} // namespace ktmcore::state
