#include <ktmcore/state/abilities.hpp>
#include "../protocol/fields.hpp"

namespace ktmcore::state {
using namespace serialization;
using protocol::detail::field;
using protocol::detail::number;
using protocol::detail::write;
namespace {
int64_t read(const Object& row,int tag) {
    auto n=number(row,tag);
    return n?*n:0;
}
int64_t elapsed(int64_t now,int64_t start) {
    return int64_t(std::uint64_t(now)-std::uint64_t(start));
}
} // namespace
int level(const Object& skill) {
    auto n=read(skill,3);
    return n>0 ? int((std::uint64_t(n)+std::uint64_t(read(skill,6)))&255) : 0;
}
bool cooling(const Object& skill,int64_t server_ticks) {
    return read(skill,5)>elapsed(server_ticks,read(skill,4));
}
bool cooldown_over(const Object& change,int64_t local_ticks) {
    return elapsed(local_ticks,read(change,2))>=read(change,3);
}

bool abilities(Entity& role,int command,const Object& row,std::string_view exclusions) {
    if (role.fields.empty()) return false;
    if (command==45000) {
        auto list=field(row,2);
        role.set(49,read(row,1));
        write(role.fields,28,list?*list:Value{});
        return true;
    }
    if (command!=45011 && command!=45024) return false;
    for (auto& [tag,value]:role.fields) {
        if (tag!=28) continue;
        auto list=std::get_if<List>(&value.data);
        if (!list) return false;
        std::vector<protocol::Cooldown> skills;
        std::vector<Object*> rows;
        for (auto& item:*list) {
            if (auto entry=std::get_if<Object>(&item.data)) {
                skills.push_back({read(*entry,2),read(*entry,4),read(*entry,5)});
                rows.push_back(entry);
            }
        }
        if (command==45011) {
            if (!number(row,1) || !protocol::update_cooldown(skills,{read(row,1),read(row,2),read(row,3)}))
                return false;
        } else protocol::reset_cooldowns(skills,exclusions);
        for (std::size_t i=0;i<skills.size();++i) {
            write(*rows[i],4,{skills[i].start});
            write(*rows[i],5,{skills[i].duration});
        }
        return true;
    }
    return false;
}
std::vector<protocol::Buff> effects(const Entity& actor,int tag) {
    auto f=field(actor.fields,tag);
    auto list=f?std::get_if<List>(&f->data):nullptr;
    std::vector<protocol::Buff> out;
    if (!list) return out;
    for (auto& item:*list) {
        auto row=std::get_if<Object>(&item.data);
        if (!row) continue;
        auto text=field(*row,6);
        auto note=text?std::get_if<std::string>(&text->data):nullptr;
        out.push_back({read(*row,1),read(*row,2),read(*row,3),read(*row,4),note?std::optional{*note}:std::nullopt});
    }
    return out;
}
std::optional<BuffEvent> buff(Character& who,const Population& population,const Object& row) {
    if (!number(who.role.fields,1) || !number(row,1) || !number(row,2)) return {};
    auto active=read(row,7);
    if (active!=0 && active!=1) return {};
    auto id=read(row,1);
    auto npc=population.residents.find(int64_t(std::uint64_t(id)-0x7f000000));
    auto target=protocol::buff_target(id,who.role.number(1),{population.monsters.contains(id),
        who.peers.contains(id),who.bots.contains(id),npc!=population.residents.end()});
    if (!target) return {};
    if (*target==protocol::Target::none) return BuffEvent{row,npc==population.residents.end()?nullptr:npc->second};
    bool monster=*target==protocol::Target::monster;
    auto actor=monster?population.monsters.at(id).get():who.actor(id);
    if (!actor) return {};
    auto tag=monster?14:36;
    auto old=field(actor->fields,tag);
    auto list=old?std::get_if<List>(&old->data):nullptr;
    List next;
    if (list) {
        for (auto& item:*list) {
            auto entry=std::get_if<Object>(&item.data);
            if (!entry || read(*entry,1)!=read(row,2)) next.push_back(item);
        }
    }
    if (active) {
        auto text=*target==protocol::Target::local?field(row,8):nullptr;
        next.push_back({Object{{1,{read(row,2)}},{2,{read(row,4)}},{3,{read(row,5)}},
                               {4,{read(row,6)}},{5,{int64_t{0}}},{6,text?*text:Value{}}}});
    }
    write(actor->fields,tag,{std::move(next)});
    return BuffEvent{row,{}};
}
} // namespace ktmcore::state
