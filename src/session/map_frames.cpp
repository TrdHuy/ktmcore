#include <ktmcore/session/world.hpp>
#include "../protocol/fields.hpp"
#include "../text.hpp"
#include <algorithm>
namespace ktmcore::session {
using namespace serialization;
using namespace state;
using namespace protocol::detail;
namespace {
List* roster(Object& fields,int key) {
    for (auto& [tag,value]:fields)
        if (tag==key) return std::get_if<List>(&value.data);
    return nullptr;
}
void replace_tasks(Entity& role,Population& population,List& next) {
    Tasks previous,updates;
    if (auto list=roster(role.fields,29))
        for (auto& v:*list) if (auto row=std::get_if<Object>(&v.data)) {
            auto id=number(*row,1),state=number(*row,2);
            if (id && state) previous.try_emplace(*id,*state);
        }
    std::map<int64_t,Object*> first;
    for (auto& v:next) if (auto row=std::get_if<Object>(&v.data)) {
        auto id=number(*row,1),state=number(*row,2);
        if (!id || !state) continue;
        updates[*id]=*state;
        auto [it,inserted]=first.try_emplace(*id,row);
        if (!inserted) write(*it->second,2,{*state});
    }
    write(role.fields,29,{std::move(next)});
    population.mark(updates,previous);
}
} // namespace
void World::scene(const Frame& frame,const Schema& schema,WorldEvent& out) {
    auto cmd=frame.command;
    auto& body=frame.body;
    auto& role=character.role;
    if (cmd==153) {
        std::string text(body.begin(),body.end());
        auto fields=split_fields(text);
        if (fields.size()!=2) return;
        auto id=parse_integer(fields[0]),status=parse_integer(fields[1]);
        if (!id || !status) return;
        population.mark({{*id,*status}});
        if (auto list=roster(role.fields,29)) for (auto& v:*list)
            if (auto row=std::get_if<Object>(&v.data))
                if (auto key=number(*row,1);key && *key==*id) {
                    write(*row,2,{*status});
                    break;
                }
    } else if (cmd==154) {
        if (auto row=decode_message(schema,"npc_states",body))
            if (auto next=roster(*row,1)) replace_tasks(role,population,*next);
    } else if (cmd==119) {
        auto data=decode_message(schema,"monster_realive_data",body,{1,2,3});
        if (!data) return;
        Entity row(std::move(*data));
        auto id=row.number(1);
        auto monster=population.monsters.find(id);
        if (monster!=population.monsters.end() && monster->second) {
            auto& creature=monster->second;
            creature->set(4,row.number(5));
            for (int i=2;i<=4;++i) creature->set(4+i,row.number(i));
            creature->set(9,row.number(6));
            auto& stage=population.stage;
            if (stage.live.contains(id)) stage.live[id]=creature;
            else if (std::ranges::find(stage.pending,creature)==stage.pending.end()) stage.receive(creature);
            population.changed=true;
        } else {
            auto unit=character.actor(id);
            if (!unit && character.bots.contains(id)) unit=character.bots.at(id).get();
            if (!unit || unit->fields.empty()) return;
            unit->set(13,row.number(2));
            unit->set(14,row.number(3));
            for (int i=0;i<3;++i) unit->set(16+i*2,row.number(6+i));
            if (unit==&role) {
                unit->set(15,row.number(4));
                out.close_revival=true;
            } else out.peer_health={{id,row.number(6)}};
        }
        out.scene.revived=SceneUpdate::Revival{id,row.number(2),row.number(3),row.number(4),
                                               monster!=population.monsters.end() && bool(monster->second)};
    } else if (cmd==50042) {
        if (auto row=decode_message(schema,"g2_c_progress_bar",body,{1}))
            if (auto n=number(*row,1);n && (*n==1 || *n==2)) out.scene.data=std::move(row);
    } else if (cmd==50153) {
        if (auto row=decode_message(schema,"g2_c_captcha",body,{1}))
            if (auto v=field(*row,1))
                if (auto bytes=std::get_if<Bytes>(&v->data);bytes && !bytes->empty()) out.scene.data=std::move(row);
    } else out.scene.data=decode_message(schema,cmd==50123?"owners":"specials",body);
}
} // namespace ktmcore::session
