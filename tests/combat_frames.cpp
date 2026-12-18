#include <ktmcore/session/world.hpp>
#include <ktmcore/serialization/layouts.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
using namespace ktmcore::serialization;
int main(int argc,char**) {
    auto schema=build_schema({{"skill_result","int int int int int",{}},{"g2_c_use_skill","int int int int int bool",{}},
        {"g2_c_use_skill_result","int int int",{}},{"g2_c_sprite_series_state","int int float int int int",{}},
        {"g2_c_sprite_invisible_state_changed","int int",{}},{"g2_c_create_bullet","int int int int int int int int float bool float int",{}},
        {"g2_c_bullet_explode","int int int int float int",{}},{"trap_role","int int int int float int",{}}});
    require(bool(schema),"schema");
    install_world_layouts(*schema);
    using ktmcore::state::Entity;
    World w;
    w.bind({{1,{int64_t{1}}},{16,{int64_t{10}}}});
    auto make=[](int64_t id){return std::make_shared<Entity>(Object{{1,{id}},{16,{int64_t{10}}}});};
    auto& peer=w.character.peers[2]=make(2);
    auto& bot=w.character.bots[3]=make(3);
    auto& mob=w.population.monsters[4]=make(4);
    mob->set(9,10);
    mob->set(15,11);
    w.population.residents[5]=make(5);
    auto check=[&](int cmd,Bytes body) {
        auto e=w.receive({cmd,body},*schema,true,1234);
        require(e.handled,"routed");
        auto& c=e.combat;
        if(argc>1) std::cout<<cmd<<" "<<c.hits.size()<<" "<<c.health.size()+bool(c.steering)<<" "
            <<bool(c.cast)<<" "<<bool(c.skill)<<" "<<c.visuals.size()+bool(c.remove)<<" "
            <<w.character.role.number(16)<<" "<<peer->number(16)<<" "<<bot->number(16)<<" "<<mob->number(9)<<"\n";
        return c;
    };
    for (uint8_t target:{1,2,3,4,5,6}) {
        for (uint8_t source:{1,2}) check(45014,{8,source,16,target,24,1,32,3,40,uint8_t(source+target)});
        for (int cmd:{45010,45021,45023}) check(cmd,{8,target,16,1,24,2});
    }
    auto batch=check(45022,{10,8,8,1,16,2,24,1,40,3,10,8,8,1,16,2,24,1,40,1});
    require(batch.health.size()==2 && batch.health[0].second==3 && batch.health[1].second==1,"ordered health");
    check(45009,{8,1});
    for(int cmd:{45012,45013,45017,45018,50012}) {
        check(cmd,{});
        check(cmd,cmd==45017 || cmd==45018?Bytes{10,2,16,1}:Bytes{8,2,16,1});
    }
    check(50013,{'4',':','1'});
    check(50013,{'4',':','x'});
    require(bot->number(16)==10,"bot HP unchanged");
}
