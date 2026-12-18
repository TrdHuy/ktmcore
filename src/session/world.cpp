#include <ktmcore/protocol/inventory.hpp>
#include <ktmcore/session/world.hpp>
#include "../protocol/fields.hpp"
#include <algorithm>

namespace ktmcore::session {
using namespace serialization;
using namespace state;
void install_world_layouts(Schema& schema) {
    schema.try_emplace("standings",Layout{{"*team_battle_info"},{{1,{List{}}}}});
    schema.try_emplace("search",Layout{{"*role_data_mini"},{{1,{List{}}}}});
    schema.try_emplace("profile",Layout{{"role_attributes","bool"},{{1,{}},{2,{false}}}});
    schema.try_emplace("npc_states",Layout{{"*npctask_state"},{{1,{List{}}}}});
    schema.try_emplace("specials",Layout{{"*local_map_monster_data"},{{1,{List{}}}}});
    schema.try_emplace("owners",Layout{{"*guild_war_mini_map"},{{1,{List{}}}}});
    schema.try_emplace("results",Layout{{"*skill_result"},{{1,{List{}}}}});
    schema.try_emplace("flights",Layout{{"*g2_c_create_bullet"},{{1,{List{}}}}});
    schema.try_emplace("bursts",Layout{{"*g2_c_bullet_explode"},{{1,{List{}}}}});
    schema.try_emplace("families",Layout{{"*family_info"},{{1,{List{}}}}});
    schema.try_emplace("friends",Layout{{"*friend_data"},{{1,{List{}}}}});
    schema.try_emplace("mail",Layout{{"*mail_data"},{{1,{List{}}}}});
    schema.try_emplace("team_change",Layout{{"*team_member_attributes"},{{1,{List{}}}}});
    schema.try_emplace("items",Layout{{"*goods_data"},{{1,{List{}}}}});
    schema.try_emplace("marks",Layout{{"*g2_c_show_debug_object"},{{1,{List{}}}}});
    schema.try_emplace("skills",Layout{{"int","*skill_data"},{}});
}
void World::entering() {
    character.role=Entity{};
    goods.entering();
}
void World::bind(Object fields) {
    character.role=Entity(std::move(fields));
    auto& role=character.role;
    Storage::Rows bag;
    if (auto value=protocol::detail::field(role.fields,27)) {
        if (auto rows=std::get_if<List>(&value->data)) {
            for (auto& item:*rows)
                if (auto row=std::get_if<Object>(&item.data)) bag.push_back(*row);
        }
        // Keep a single source of truth for goods, including early arrivals.
        std::erase_if(role.fields,[](auto& pair){return pair.first==27;});
    }
    goods.bind(role.number(1),std::move(bag));
    goods.silver=role.number(42);
    team.bind(protocol::detail::number(role.fields,34)?role.number(34):-1,
              protocol::detail::number(role.fields,35)?role.number(35):-1);
}
WorldEvent World::receive(const Frame& frame,const Schema& schema,bool active,std::int64_t now_ms) {
    auto& role=character.role;
    auto id=role.number(1);
    auto cmd=frame.command;
    auto& body=frame.body;
    auto text=[&]{return std::string(body.begin(),body.end());};
    auto decode=[&](std::string_view name,std::vector<std::uint32_t> required={1}) {
        return decode_message(schema,name,body,std::move(required));
    };
    WorldEvent out;
    if ((cmd==50109 || cmd==50123) && std::ranges::find(territory_replies,cmd)==territory_replies.end())
        territory_replies.push_back(cmd);
    switch(cmd) {
    case 26: case 616: case 50061: case 50062: case 50063: case 50064: case 50071:
    case 50072: case 50081: case 50095: case 50124: case 50135: case 50154:
        activity(frame,schema,out.activity);
        break;
    case 111: case 151: case 152: case 159: case 516: case 50001: case 50002: case 50010:
    case 50060: case 50065: case 50066: case 50076: case 50099: case 50140:
        profile(frame,schema,out.profile);
        break;
    case 125: case 139: case 156: case 50005: case 50030: case 50033:
        quest(frame,schema,out);
        break;
    case 119: case 153: case 154: case 50042: case 50123: case 50150: case 50153:
        scene(frame,schema,out);
        break;
    case 45009: case 45010: case 45012: case 45013: case 45014: case 45017: case 45018:
    case 45021: case 45022: case 45023: case 50012: case 50013:
        combat(frame,schema,now_ms,out.combat);
        break;
    case 137: case 50044: case 50045: case 50078: case 50079:
        windows(frame,schema,out);
        break;
    case 32123:
        out.server_test=true;
        break;
    case 163:
        if (auto update=protocol::forge_notice(text(),id))
            out.goods.reload=goods.storage.update_bag(update->db,{{4,{update->forge}},{10,{update->binding}}})
                             && update->positive;
        break;
    case 428:
        if (auto row=decode("goods_data"))
            if (auto db=protocol::detail::number(*row,1))
                out.goods.reload=goods.storage.update_bag(*db,protocol::property_delta(*row));
        break;
    case 50047: case 50048: case 50049: case 50075: case 50137: case 50138: {
        using Op=protocol::ForgeOp;
        auto op=cmd==50047?Op::enhance:cmd==50048?Op::compose:cmd==50049?Op::split:
                cmd==50075?Op::signet:cmd==50137?Op::refine:Op::clear;
        out.forge=protocol::forge_result(op,text());
        break;
    }
    case 50058:
        out.production=true;
        break;
    case 50059: {
        auto result=craft.finish(text());
        out.production=result.accepted;
        if (auto job=result.progress)
            out.changes=character.text(50057,std::to_string(job->id)+":"+std::to_string(job->level)+":"+
                                      std::to_string(job->experience),titles);
        break;
    }
    case 541: case 542: case 543: case 544: case 553: case 554:
    case 634: case 635: case 637: case 638: case 850: case 851:
        out.reward=rewards.receive(cmd,body,schema,int(role.number(5)),now_ms);
        break;
    case 50082: case 50084: case 50085: case 50087: case 50089: case 50090: case 50092:
    case 50100: case 50101: case 50102: case 50103: case 50104: case 50105: case 50106:
    case 50107: case 50108: case 50109: case 50110: case 50111: case 50113: case 50114:
    case 50115: case 50116: case 50118: case 50120:
        groups(frame,schema,out);
        break;
    case 128: case 129: case 172: case 173: case 175: case 176: case 177:
    case 50032: case 50043: case 50200:
        market(frame,schema,out);
        break;
    case 142: case 143: case 144: case 145: case 146:
    case 365: case 366: case 367: case 368:
    case 50034: case 50036: case 50037: case 50053: case 50054: case 50139:
    case 50016: case 50017: case 50018: case 50019: case 50020: case 50021:
    case 50022: case 50023: case 50024: case 50025: case 50026: case 50027:
        social(frame,schema,active,out);
        break;
    case 107: case 110: case 127: case 211: case 413: case 45019:
    case 50046: case 50073: case 50074: case 50134:
        remote(frame,schema,now_ms,out);
        break;
    case 147: case 148: case 408: case 409: case 122:
    case 50039: case 50040: case 50050: case 50051:
        population.receive(cmd,body,role.number(12),schema,items);
        break;
    case 130:
        if (auto row=decode("add_goods_data",{1,3})) out.goods=goods.add(std::move(*row),active);
        break;
    case 174: out.goods=goods.moved(text(),active); break;
    case 131:
        out.goods=goods.delta(body,active);
        break;
    case 206: case 237: case 244:
        out.goods=goods.reload(cmd,body,schema,active);
        break;
    case 762: case 764:
        out.balance=goods.balance(cmd,text());
        if (cmd==764 && out.balance) role.set(42,*out.balance);
        break;
    case 138: case 141: case 170: case 213: case 50055: case 50056: case 50057:
    case 50070: case 50122: case 50130: case 50131: case 50133: {
        auto level=role.number(5);
        out.changes=character.text(cmd,text(),titles);
        out.level_changed=cmd==141 && role.number(5)!=level;
        break;
    }
    case 50003:
        if (auto row=decode("role_faction_changed");row && character.apply(cmd,*row)) hotkeys=Hotkeys{};
        break;
    case 50067: case 50068:
        if (auto row=decode(cmd==50068?"g2_c_role_name_changed":"g2_c_role_title_changed"))
            character.apply(cmd,*row,population.monsters);
        if (cmd==50068) population.changed=true;
        break;
    case 50069:
        if (auto row=decode("repute_info",{})) character.apply(cmd,*row);
        break;
    case 161:
        out.relocation=character.relocate(text());
        break;
    case 120:
        if (auto row=decode("sprite_relife_data")) {
            out.refresh=character.refresh(*row,population);
            if (out.refresh==Refresh::peer) {
                Entity e(std::move(*row));
                out.peer_health={{e.number(1),e.number(5)}};
            }
        }
        break;
    case 183:
        if (auto target=character.fall(text())) {
            if (monster_health(population,*target,0)) population.changed=true;
            if (character.bots.contains(*target) || character.peers.contains(*target))
                out.peer_health={{*target,0}};
        }
        break;
    case 166:
        if (auto row=decode("sprite_life_change_data")) {
            character.apply(cmd,*row);
            Entity e(std::move(*row));
            auto target=e.number(1),hp=e.number(2),limit=e.number(5);
            if (monster_health(population,target,hp,limit)) population.changed=true;
            out.close_revival=target==id && hp>0;
            if (auto it=character.bots.find(target);it!=character.bots.end()) {
                it->second->set(16,hp);
                it->second->set(17,limit);
            }
            if (character.bots.contains(target) || character.peers.contains(target))
                out.peer_health={{target,hp}};
        }
        break;
    case 45025:
        if (auto row=decode("g2_c_attack_speed_changed")) {
            Entity e(std::move(*row));
            auto target=e.number(1);
            if (auto actor=character.actor(target)) {
                actor->set(48,e.number(2));
                actor->set(55,e.number(3));
            } else if (auto it=population.monsters.find(target);it!=population.monsters.end())
                it->second->set(15,e.number(2));
        }
        break;
    case 45016: case 45020: case 50007: {
        auto layout=cmd==45016?"g2_c_blink_to_position":cmd==45020?"g2_c_fly_to_position":"g2_c_sprite_change_action";
        if (auto row=decode(layout)) out.posture=posture(cmd,*row,character,population);
        break;
    }
    case 45000: case 45011:
        if (auto row=cmd==45000?decode("skills",{}):decode("g2_c_skill_cooldown"))
            abilities(role,cmd,*row);
        break;
    case 45024:
        abilities(role,cmd,{},text());
        break;
    case 45015:
        if (auto row=decode("g2_c_sprite_buff",{1,2})) out.buff=buff(character,population,*row);
        break;
    case 50009:
        if (auto row=decode("marks",{})) out.marks=marks(*row);
        break;
    case 162:
        if (active) out.forced=transition.forced(text(),id,role);
        break;
    case 123:
        out.map_reply=transition.receive(body,id,character,population,trade,
            protocol::detail::number(role.fields,34)?role.number(34):-1,schema);
        if (out.map_reply->transfer) {
            dialog.reset();
            player_stage={};
            bot_stage={};
            duel={};
            stalls.clear();
            family.clear();
            guild.clear();
            if (team.id()==-1) team.clear();
            else team.dismiss();
        }
        out.close_revival=out.map_reply->close_revival;
        break;
    default:
        out.handled=false;
    }
    return out;
}
} // namespace ktmcore::session
