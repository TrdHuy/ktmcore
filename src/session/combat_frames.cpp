#include <ktmcore/session/world.hpp>
#include "../protocol/fields.hpp"
#include "../text.hpp"
namespace ktmcore::session {
using namespace serialization;
using namespace state;
using namespace protocol::detail;
void World::combat(const Frame& frame,const Schema& schema,int64_t now,CombatUpdate& out) {
    auto cmd=frame.command;
    auto& body=frame.body;
    auto id=character.role.number(1);
    using Actor=CombatUpdate::Actor;
    auto decode=[&](std::string_view layout,std::vector<std::uint32_t> required={}) {
        return decode_message(schema,layout,body,std::move(required));
    };
    auto many=[&](std::string_view layout,auto accept) {
        if (auto data=decode(layout))
            if (auto v=field(*data,1))
                if (auto list=std::get_if<List>(&v->data))
                    for (auto& entry:*list)
                        if (auto row=std::get_if<Object>(&entry.data)) accept(*row);
    };
    if (cmd==45014 || cmd==45022) {
        if (character.role.fields.empty()) return;
        auto apply=[&](const Object& fields) {
            auto n=[&](int tag){auto p=number(fields,tag); return p?*p:int64_t{};};
            protocol::Hit hit{n(1),n(2),n(3),n(4),n(5)};
            auto target=hit.target;
            auto find=[&](const Records& rows)->Record {
                auto it=rows.find(target);
                return it==rows.end()?nullptr:it->second;
            };
            auto mob=find(population.monsters),peer=find(character.peers),bot=find(character.bots);
            auto effect=protocol::resolve_hit(hit,id,{bool(mob),bool(peer),bool(bot)});
            if (!effect) return;
            switch (effect->write) {
            case protocol::Target::local: character.role.set(16,hit.hp); break;
            case protocol::Target::monster: mob->set(9,hit.hp); break;
            case protocol::Target::peer: peer->set(16,hit.hp); break;
            case protocol::Target::none: break;
            }
            if (mob) population.changed=true;
            else if (!effect->local && peer) out.health.emplace_back(target,hit.hp);
            else if (bot && bot->number(16)<=0) bot_stage.bot_death(target,now);
            if (effect->show) out.hits.push_back({hit,effect->taken,effect->local,bool(mob),
                                                  mob?mob->number(6):0,mob?mob->number(7):0});
        };
        if (cmd==45022) many("results",apply);
        else if (auto row=decode("skill_result",{2,3})) apply(*row);
    } else if (cmd==45009) out.cast=decode("g2_c_use_skill_result");
    else if (cmd==45010) {
        out.skill=decode("g2_c_use_skill");
        if (!out.skill) return;
        auto who=number(*out.skill,1);
        if (!who) return;
        if (*who==id) out.cast=out.skill;
        else if (auto mob=population.monsters.find(*who);mob!=population.monsters.end() && mob->second)
            out.steering=CombatUpdate::Cue{Actor::monster,*out.skill,mob->second->number(15)};
    } else if (cmd==45021 || cmd==45023) {
        auto data=cmd==45021?decode("g2_c_sprite_series_state",{1,2}):decode("g2_c_sprite_invisible_state_changed",{1});
        if (!data) return;
        auto who=number(*data,1);
        if (!who) return;
        Actor actor;
        if (*who==id) actor=Actor::local;
        else if (character.peers.contains(*who)) actor=Actor::peer;
        else if (population.monsters.contains(*who)) actor=Actor::monster;
        else if (cmd==45023 && population.residents.contains(*who)) actor=Actor::resident;
        else return;
        out.steering=CombatUpdate::Cue{actor,std::move(*data)};
    } else if (cmd==50013) {
        std::string text(body.begin(),body.end());
        auto parts=split_fields(text);
        if (parts.size()==2 && parse_integer(parts[1])) out.remove=parse_integer(parts[0]);
    } else if (cmd==50012) {
        auto row=decode("trap_role",{1,2});
        if (!row) return;
        auto get=[&](int tag){auto v=field(*row,tag);return v?*v:Value{};};
        out.visuals.push_back({{1,get(1)},{2,get(2)},{3,get(3)},{4,get(4)},{5,get(3)},{6,get(4)},
                               {7,{int64_t{-1}}},{8,{int64_t{0}}},{9,get(5)},{10,{true}},{11,{0.0}},{12,get(6)}});
    } else if (cmd==45017 || cmd==45018) {
        many(cmd==45017?"flights":"bursts",[&](const Object& row){out.visuals.push_back(row);});
    } else if (auto row=decode(cmd==45012?"g2_c_create_bullet":"g2_c_bullet_explode",{2})) {
        out.visuals.push_back(std::move(*row));
    }
}
} // namespace ktmcore::session
