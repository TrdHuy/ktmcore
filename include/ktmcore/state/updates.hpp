#pragma once
#include <ktmcore/state/population.hpp>
namespace ktmcore::state {
enum class Gain { bound, coins, gems, bound_gems, stamina, activity, experience };
struct Changes {
    std::vector<std::pair<Gain,int64_t>> gains;
    std::optional<std::pair<int64_t,int64_t>> portrait;
};
struct Relocation { int64_t id,x,y,direction; };
enum class Refresh { none,local,peer,monster };
struct Character {
    Entity role;
    Records peers,bots;
    [[nodiscard]] const serialization::List& titles() const;
    Changes text(int command,std::string_view,const std::set<int64_t>& catalog={});
    bool apply(int command,const serialization::Object&,const Records& monsters={});
    [[nodiscard]] std::optional<Relocation> relocate(std::string_view);
    // Command 183: zero health for the role, a player or a bot. The host passes
    // the id to monster_health for the rest.
    [[nodiscard]] std::optional<std::int64_t> fall(std::string_view);
    Refresh refresh(const serialization::Object&,Population&);
    Entity* actor(int64_t id);
};
bool monster_health(Population&,int64_t id,int64_t hp,int64_t limit=-1);
using Shortcut=std::pair<int,std::string>;
class Hotkeys {
    std::vector<std::pair<int,int64_t>> pending;
public:
    void change(Entity&,std::optional<std::string> keys,std::optional<std::string> aura,int64_t now);
    [[nodiscard]] std::vector<Shortcut> due(const Entity&,int64_t now);
    [[nodiscard]] static std::optional<Shortcut> toggle(Entity&);
};
} // namespace ktmcore::state
