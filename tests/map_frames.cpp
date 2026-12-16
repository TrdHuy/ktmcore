#include <ktmcore/session/world.hpp>
#include <ktmcore/serialization/layouts.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
using namespace ktmcore::serialization;
int main(int argc,char**) {
    auto schema=build_schema({{"monster_realive_data","int int int int int int int int",{}},
        {"npctask_state","int int",{}},{"g2_c_captcha","bytes *text short short",{}},
        {"g2_c_progress_bar","int float float text",{}},{"local_map_monster_data","text int int bool bool",{}},
        {"guild_war_mini_map","int text int text int int",{}}});
    require(bool(schema),"layouts");
    install_world_layouts(*schema);
    using ktmcore::state::Entity;
    World w;
    Object old{{1,{int64_t{6}}},{2,{int64_t{9}}}};
    w.bind({{1,{int64_t{1}}},{29,{List{Value{old}}}}});
    auto unit=[](int64_t id){return std::make_shared<Entity>(Object{{1,{id}},{2,{id}}});};
    w.character.peers[2]=unit(2);
    w.character.bots[3]=unit(3);
    auto& p=w.population;
    p.monsters[4]=unit(4);
    p.residents[5]=unit(5);
    p.residents[6]=unit(6);
    auto check=[&](int cmd,Bytes body) {
        auto e=w.receive({cmd,body},*schema,true);
        require(e.handled,"scene routed");
        auto& a=e.scene;
        if(argc>1) std::cout<<cmd<<" "<<bool(a.data)<<" "<<bool(a.revived)<<" "<<e.close_revival<<" "
            <<p.stage.pending.size()<<" "<<p.residents.at(5)->task.value_or(-1)<<" "
            <<p.residents.at(6)->task.value_or(-1)<<" "<<p.revision<<" "<<w.territory_replies.size()<<"\n";
        return e;
    };
    for (uint8_t id:{1,2,3,4,4,7}) check(119,{8,id,16,2,24,3,32,4,40,5,48,6,56,7,64,8});
    require(w.character.role.number(20)==8 && w.character.bots.at(3)->number(18)==7,"restored");
    require(p.stage.pending.size()==1 && p.monsters.at(4)->number(9)==6,"single respawn");
    check(154,{10,4,8,5,16,2,10,4,8,5,16,3});
    require(p.residents.at(6)->task==9 && p.residents.at(5)->task==3,"omitted and duplicate");
    check(153,{'5',':','4'});
    check(153,{'5',':','x'});
    check(154,{});
    for(int cmd:{50109,50123,50150,50153,50042}) {
        check(cmd,{255});
        check(cmd,{});
    }
    check(50153,{10,1,65});
    check(50042,{8,1});
    check(50042,{8,3});
    require(w.territory_replies.size()==2,"even invalid responses end wait once");
}
