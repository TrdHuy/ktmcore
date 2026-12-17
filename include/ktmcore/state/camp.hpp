#pragma once
#include <ktmcore/state/population.hpp>
#include <ktmcore/state/relations.hpp>
#include <functional>

namespace ktmcore::state {
struct Supply { int64_t id,count,detail,kind; };
struct CampContext {
    bool invite=false,wine=false,buffed=false,zone=false;
    int64_t group=-1,group_size=0;
    std::vector<std::pair<int64_t,int64_t>> nearby;
    std::optional<std::vector<Supply>> goods;
};
struct Support {
    Keys invites;
    std::optional<int64_t> wine;
    bool missing=false;
};
// The caller runs Gathering::tick for start/approach and clears it on restart.
enum class CampStep { none,start,approach,restart };
class Camp {
    int64_t invite_at=0,wine_at=0,warn_at=0,check_at=0,deadline=0,restart_at=0;
    bool visible=false;
    Records ignored;
public:
    int64_t target=-1,mode=0;
    void stop();
    void reset(int64_t fight);
    [[nodiscard]] bool busy() const { return target>=0 || restart_at>0; }
    // Whether the gathering progress bar has appeared for the current target.
    [[nodiscard]] bool showing() const { return visible; }
    [[nodiscard]] Support support(int64_t now,const CampContext&);
    [[nodiscard]] int64_t choose(int64_t now,Position hero,const FieldObjects&);
    [[nodiscard]] CampStep tick(int64_t now,bool enabled,bool idle,bool progress,Position hero,
                                const FieldObjects&,bool approaching);
};
struct Order {
    std::optional<int64_t> take={},goods={};
    std::optional<Position> walk={};
    bool warning=false;
};
class Loot {
    Record target;
public:
    int64_t approach=-1,blocked_until=0;
    bool selling=false;
    void selected(int64_t id,int64_t now);
    void cancel();
    [[nodiscard]] bool current(const Records&) const;
    [[nodiscard]] Order order(Record,Position hero,const std::function<bool(Position)>& walkable);
};
} // namespace ktmcore::state
