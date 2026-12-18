#include <ktmcore/session/world.hpp>
#include "../protocol/fields.hpp"
#include "../text.hpp"

namespace ktmcore::session {
using namespace serialization;
using namespace state;
using protocol::detail::write;
using protocol::detail::field;
using std::int64_t;
namespace {
Record inflate(const Entity& mini,const Schema& schema) {
    auto full=decode_message(schema,"role_data",{});
    if (!full) return {};
    constexpr int targets[]={0,37,1,2,3,4,45,5,13,14,15,16,17,36,50,0,0,0,0,0,0,54,
                             34,35,12,24,0,48,55,10,11,51,33,57,58,6,0,60,8,0,38,39,62,64};
    for (auto& [tag,value]:mini.fields)
        if (tag>0 && tag<int(std::size(targets)) && targets[tag]) write(*full,targets[tag],value);
    return std::make_shared<Entity>(std::move(*full));
}
} // namespace
void World::remote(const Frame& frame,const Schema& schema,int64_t now,WorldEvent& out) {
    auto cmd=frame.command;
    auto& body=frame.body;
    bool bot=cmd==50073 || cmd==50074;
    auto& actors=bot?character.bots:character.peers;
    auto& queue=bot?bot_stage:player_stage;
    auto leader=character.role.number(1);
    if (cmd==127 || cmd==50074 || cmd==50046) {
        std::string text(body.begin(),body.end());
        auto parts=split_fields(text);
        if (parts.size()!=2) return;
        auto id=parse_integer(parts[0]),other=parse_integer(parts[1]);
        if (!id || !other) return;
        if (cmd==50046) {
            if (auto actor=character.actor(*id)) {
                write(actor->fields,54,{*other==1});
                if (*id!=leader && actor->appearance) out.gear=*id;
            }
            return;
        }
        if (cmd==127) population.remove(cmd,text,character.role.number(12));
        if ((cmd==127 || *other==character.role.number(12)) && actors.erase(*id)) {
            queue.remove(*id);
            out.left=*id;
        }
        return;
    }
    if (cmd==110 || cmd==50073 || cmd==50134) {
        auto decoded=decode_message(schema,"role_data_mini",body,{2});
        if (!decoded) return;
        Entity mini(std::move(*decoded));
        auto id=mini.number(2);
        if (id<=0 || id==leader) return;
        if (cmd!=50134) {
            auto full=inflate(mini,schema);
            if (!full) return;
            actors[id]=full;
            queue.pending.push_back(full);
        }
        if (auto it=actors.find(id);it!=actors.end()) {
            auto& actor=*it->second;
            if (auto mounted=field(mini.fields,21)) write(actor.fields,54,*mounted);
            actor.appearance=Appearance{{mini.number(15),mini.number(16),mini.number(18),mini.number(19),mini.number(20)},
                                         mini.number(17),mini.number(26)};
            if (cmd==50134 && queue.live.contains(id)) out.gear=id;
        }
        return;
    }
    auto layout=cmd==211?"load_already_data":cmd==107?"sprite_notify_other_move_data":
                cmd==413?"sprite_stop_move":"g2_c_move_speed_changed";
    auto decoded=decode_message(schema,layout,body,{1});
    if (!decoded) return;
    Entity row(std::move(*decoded));
    auto id=row.number(1);
    if (cmd==211) {
        Arrival a{id,row.number(2),row.number(3),row.number(4),row.number(5),row.text(6),
                  row.number(7),row.number(8),row.number(9)};
        if (character.peers.contains(id)) out.arrival=player_stage.loaded(a,character.peers.at(id),true,now);
        else if (character.bots.contains(id)) out.arrival=bot_stage.loaded(a,character.bots.at(id),false,now);
        else if ((out.arrival=population.stage.loaded(a))) population.changed=true;
        return;
    }
    if (character.role.fields.empty()) return;
    bool monster=population.monsters.contains(id);
    auto actor=monster?population.monsters.at(id).get():character.actor(id);
    if (!actor && character.bots.contains(id)) actor=character.bots.at(id).get();
    if (!actor || actor->fields.empty()) return;
    bool stop=cmd==413,speed=stop || cmd==45019;
    if (speed) actor->set(monster?13:50,row.number(stop?5:2));
    if (stop && monster) {
        actor->set(6,row.number(2));
        actor->set(7,row.number(3));
        actor->set(8,row.number(6));
    }
    bool path=cmd==107 && actor->number(monster?9:16)>0;
    bool notify_speed=speed && !monster && id!=leader;
    if (path || stop || notify_speed) out.motion=WorldEvent::Motion{std::move(row),monster,id==leader,path,notify_speed,stop};
}
} // namespace ktmcore::session
