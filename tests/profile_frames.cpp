#include <ktmcore/session/world.hpp>
#include <ktmcore/serialization/layouts.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
using namespace ktmcore::serialization;
int main(int argc,char**) {
    auto schema=build_schema({{"role_data","int text",{}},{"role_data_mini","int int",{}},
        {"ranking","*role_data int int",{}},{"role_attributes","int int",{}},
        {"g2_c_show_message_box","int int text text *text",{}},{"sprite_chat","text text text int",{}},
        {"g2_c_show_revive_frame","text bool",{}}});
    require(bool(schema),"schema");
    install_world_layouts(*schema);
    World w;
    w.bind({{1,{int64_t{1}}}});
    using ktmcore::state::Entity;
    auto& peer=w.character.peers[2]=std::make_shared<Entity>(Object{{1,{int64_t{2}}}});
    auto& mob=w.population.monsters[3]=std::make_shared<Entity>();
    auto& bot=w.character.bots[4]=std::make_shared<Entity>();
    auto check=[&](int cmd,Bytes body) {
        auto e=w.receive({cmd,body},*schema,true);
        require(e.handled,"profile packet");
        auto& p=e.profile;
        if(argc>1) std::cout<<cmd<<" "<<bool(p.row || p.pin || p.allocated.value_or(false))<<" "
            <<bool(p.unavailable || p.allocated.has_value() || p.tip.has_value())<<" "
            <<w.character.role.number(10)<<" "<<w.character.role.number(11)<<" "<<w.character.role.number(51)
            <<" "<<peer->number(51)<<" "<<mob->number(12)<<" "<<bot->number(51)<<"\n";
        return p;
    };
    auto text=[&](int cmd,std::string_view str){return check(cmd,Bytes(str.begin(),str.end()));};
    for (auto val:{"1:2:3","1:4:x","2:3:4","3:4:5","4:5:6","5:6:7"}) text(151,val);
    for (auto val:{"1:9","1:8:7","4:3"}) text(152,val);
    require(mob->number(12)==5 && bot->number(51)==6 && peer->number(51)==4,"camp targets");
    require(text(516,"1:1").allocated==true,"matching allocation acknowledgement");
    require(text(516,"-1:1").allocated==false,"matching allocation rejection");
    for (auto val:{"1:2","-1:0","x:5","1:2:3","2:1","0:1"})
        require(!text(516,val).allocated.has_value(),"foreign or malformed allocation response");
    for (int cmd:{111,50065,50066,50099,50076,50001,159,50060,50010}) {
        check(cmd,{});
        check(cmd,{255});
    }
    require(bool(check(111,{8,2}).row),"inspect equipment");
    check(50065,{10,2,16,1});
    check(50066,{8,2});
    check(50099,{16,3});
    check(50001,{10,2,8,1});
    check(159,{26,1,65});
    text(50002,"example");
    require(check(50140,{}).pin,"prompt");
}
