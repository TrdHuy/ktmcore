#include <ktmcore/state/camp.hpp>
#include <cmath>
#include <limits>

namespace ktmcore::state {
namespace {
int64_t after(int64_t now,unsigned ms) {return int64_t(std::uint64_t(now)+ms);}
float distance(Position a,Position b) {
    float x=a.x-b.x,y=a.y-b.y;
    return std::sqrt(x*x+y*y);
}
} // namespace
Support Camp::support(int64_t now,const CampContext& info) {
    Support out;
    if (info.invite && now>=invite_at) {
        invite_at=after(now,5000);
        if (info.group!=-1 && info.group_size<6) {
            for (auto [id,team]:info.nearby) if (team==-1) out.invites.push_back(id);
        }
    }
    if (!info.wine || now<wine_at) return out;
    wine_at=after(now,2000);
    if (info.buffed || !info.goods || !info.zone) return out;
    for (auto& item:*info.goods) {
        if (item.count>0 && item.detail==1 && item.kind>=48 && item.kind<=52) out.wine=item.id;
    }
    if (!out.wine && now>=warn_at) {
        out.missing=true;
        warn_at=after(now,5000);
    }
    return out;
}
void Camp::stop() { target=-1; visible=false; restart_at=0; }
void Camp::reset(int64_t fight) { mode=fight; ignored.clear(); stop(); }
int64_t Camp::choose(int64_t now,Position hero,const FieldObjects& points) {
    if (now<check_at) return -1;
    check_at=after(now,2000);
    std::erase_if(ignored,[&](auto& item) {
        auto it=points.live.find(item.first);
        return it==points.live.end() || it->second!=item.second;
    });
    int64_t selected=-1;
    float best=std::numeric_limits<float>::infinity();
    for (auto id:points.order) {
        auto row=points.live.at(id);
        if (row->number(2)!=20016 || ignored.contains(id)) continue;
        auto d=distance(hero,{float(row->number(4)),float(row->number(5))});
        if (d<best) { best=d; selected=id; }
    }
    if (selected>=0) ignored[selected]=points.live.at(selected);
    return selected;
}
CampStep Camp::tick(int64_t now,bool enabled,bool idle,bool progress,Position hero,
                    const FieldObjects& points,bool approaching) {
    if (restart_at) {
        if (now<restart_at) return CampStep::none;
        stop();
        return CampStep::restart;
    }
    if (target>=0) {
        visible|=progress;
        if (visible) {
            if (!progress || !points.live.contains(target)) restart_at=after(now,1000);
            return CampStep::none;
        }
        if (approaching && points.live.contains(target)) return idle?CampStep::approach:CampStep::none;
        if (now<deadline) return CampStep::none;
        stop();
    }
    if (!enabled || !idle) return CampStep::none;
    target=choose(now,hero,points);
    if (target<0) return CampStep::none;
    deadline=after(now,2000);
    return CampStep::start;
}
void Loot::selected(int64_t id,int64_t now) {
    if (id>=0) blocked_until=after(now,400);
}
void Loot::cancel() { approach=-1; target.reset(); }
bool Loot::current(const Records& drops) const {
    auto it=drops.find(approach);
    return approach>=0 && it!=drops.end() && it->second==target;
}
Order Loot::order(Record row,Position hero,const std::function<bool(Position)>& walkable) {
    cancel();
    if (!row) return {};
    Position dest{float(row->number(3)),float(row->number(4))};
    auto gap=distance(dest,hero);
    if (gap<=50) return {row->number(2),row->number(5)};
    auto step=gap-45;
    Position goal{std::trunc(hero.x+(dest.x-hero.x)/gap*step),std::trunc(hero.y+(dest.y-hero.y)/gap*step)};
    if (!walkable(goal)) goal=dest;
    if (!walkable(goal)) return {{},{},{},true};
    approach=row->number(2);
    target=row;
    return {{},{},goal};
}
} // namespace ktmcore::state
