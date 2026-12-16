#pragma once
#include <ktmcore/state/updates.hpp>
#include <ktmcore/protocol/combat.hpp>

namespace ktmcore::state {
[[nodiscard]] int level(const serialization::Object& skill);
[[nodiscard]] bool cooling(const serialization::Object& skill,int64_t server_ticks);
[[nodiscard]] bool cooldown_over(const serialization::Object& change,int64_t local_ticks);
// Decoded skill list (45000), cooldown (45011) or reset exclusions (45024).
bool abilities(Entity&,int command,const serialization::Object&,std::string_view exclusions={});
struct BuffEvent {
    serialization::Object event;
    Record resident;
};
[[nodiscard]] std::vector<protocol::Buff> effects(const Entity&,int tag);
[[nodiscard]] std::optional<BuffEvent> buff(Character&,const Population&,const serialization::Object&);
} // namespace ktmcore::state
