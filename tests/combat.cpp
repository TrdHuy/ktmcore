#include <ktmcore/protocol/combat.hpp>
#include "test_support.hpp"

namespace {
using namespace ktmcore::protocol;
using namespace ktmcore::serialization;

void hit_resolution() {
    Hit hit{1,2,3,4,5};
    auto out = resolve_hit(hit, 1, Presence{.monster=true});
    require(out && out->show && !out->taken && out->write == Target::monster, "outgoing hit");
    auto incoming = resolve_hit(hit, 2, {});
    require(incoming && incoming->show && incoming->taken && incoming->write == Target::local,
            "incoming hit");
    hit.source = 2;
    require(resolve_hit(hit,2,{})->write == Target::none, "own event cannot overwrite local HP");
    require(resolve_hit(hit,3,Presence{.peer=true})->write == Target::peer, "other player");
    require(!resolve_hit(hit,3,{}) && resolve_hit(hit,3,Presence{.bot=true}), "unknown vs bot");
    hit.kind = 0;
    require(!resolve_hit(hit,2,{}), "zero kind ignored");
}

void buffs_and_skills() {
    std::vector<Buff> buffs{{2,3,4,0,std::nullopt}, {3,4,5,0,std::nullopt}};
    const Buff event{2, 1000, 200, 4, "visible"};
    apply_buff(buffs, event, true, false);
    require(buffs.size() == 2 && buffs[1].id == 2 && !buffs[1].text, "replace peer buff privately");
    apply_buff(buffs, event, true, true);
    require(buffs.size() == 2 && buffs[1].text == "visible", "local buff");
    apply_buff(buffs, event, false, false);
    require(buffs.size() == 1 && buffs.front().id == 3, "buff expiration");
    require(buff_target(1, 1, {}) == Target::local &&
            buff_target(2, 1, Presence{.peer=true,.bot=true}) == Target::peer &&
            buff_target(3, 1, Presence{.resident=true}) == Target::none &&
            !buff_target(4, 1, {}), "buff ownership");
    std::vector<Cooldown> skills{{1,30,9}, {2,31,6}, {3,32,2}};
    require(update_cooldown(skills, {2,50,7}) && !update_cooldown(skills,{5,1,2}), "known ability");
    reset_cooldowns(skills, "2:bad: 3 ");
    require(skills[0].start == 0 && skills[1].start == 50 && skills[2].start == 32,
            "exclusion list");
}

void duel_sequences() {
    Duel duel;
    require(!duel.receive(DuelOp::start, "2:name", 1, false), "idle");
    duel.receive(DuelOp::attack, "1:3", 1, false);
    duel.receive(DuelOp::attack, "1:0", 1, true);
    duel.receive(DuelOp::attack, "2:5", 1, true);
    duel.receive(DuelOp::attack, "1:2147483648", 1, true);
    require(duel.take_attackers() == std::vector<std::int64_t>{3} && duel.take_attackers().empty(), "attacker queue");
    require(duel.receive(DuelOp::invite, "+2:abc", 1, true)->name == "abc", "invite");
    duel.receive(DuelOp::mark, "2:x", 1, true);
    require(duel.hostile().contains(2), "hostile");
    duel.receive(DuelOp::unmark, "2:x", 1, true);
    require(duel.hostile().empty(), "clear");
    duel.receive(DuelOp::start, "2:x", 1, true);
    duel.receive(DuelOp::finish, "1:bad:name", 1, true);
    require(duel.opponent() == 2, "invalid finish ignored");
    duel.receive(DuelOp::finish, "1:2:name", 1, true);
    require(duel.opponent() == -1 && duel.take_result()->winner == 1 && !duel.take_result(), "result once");
    require(!duel.request(2,{},false) && duel.request(2,false,false) == "2:0" && duel.request(2,{},true) == "2", "request");
}
} // namespace

int main() {
    hit_resolution();
    buffs_and_skills();
    duel_sequences();
}
