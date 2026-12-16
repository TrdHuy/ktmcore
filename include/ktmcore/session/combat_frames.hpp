#pragma once
#include <ktmcore/protocol/combat.hpp>
namespace ktmcore::session {
struct CombatUpdate {
    struct Damage {
        protocol::Hit hit;
        bool taken,leader,monster;
        std::int64_t x,y;
    };
    enum class Actor { local,peer,monster,resident };
    struct Cue {
        Actor actor;
        serialization::Object fields;
        std::int64_t speed=0;
    };
    std::optional<Cue> steering;
    std::optional<serialization::Object> cast,skill;
    std::vector<Damage> hits;
    std::vector<std::pair<std::int64_t,std::int64_t>> health;
    std::vector<serialization::Object> visuals;
    std::optional<std::int64_t> remove;
};
} // namespace ktmcore::session
