#include <ktmcore/session/world.hpp>
#include <ktmcore/serialization/layouts.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
using namespace ktmcore::serialization;
int main(int argc,char**) {
    auto schema=build_schema({{"activity_icon_state_data","%int",{{1,{Object{}}}}},
        {"bonus_download","bool *entry",{}},{"g2_c_lucky_circle","*entry int *int",{}},
        {"g2_c_event_state","int int",{}},{"g2_c_event_notification","text text *text",{}},
        {"g2_c_kill_streak","int",{}},{"team_battle_info","int text",{}},
        {"entry","int",{}},{"song_jin_battle_ranking_info","*entry text text",{}},
        {"faction_pvp_ranking_info","*entry int *entry int",{}},{"guild_war_report","entry *entry *entry",{}}});
    require(bool(schema),"schema");
    install_world_layouts(*schema);
    World w;
    auto check=[&](int cmd,Bytes body) {
        auto e=w.receive({cmd,body},*schema,true);
        require(e.handled,"event routed");
        auto& a=e.activity;
        if(argc>1) std::cout<<cmd<<" "<<bool(a.board || !a.event.empty())<<" "<<int(a.notice!=BoardNotice::none)
            <<" "<<w.icons.size()<<" "<<(w.icons.contains(1)?w.icons.at(1):-1)<<" "<<a.bonus_received<<"\n";
        return a;
    };
    auto text=[&](int cmd,std::string_view str){return check(cmd,Bytes(str.begin(),str.end()));};
    require(!text(50072,"1:1:2:300:4:5:0:0:0:1:120:1").event.empty(),"shell");
    text(50095,"0:3_5|3_5");
    text(50135,"2:-1");
    for(int cmd:{50072,50095,50135}) text(cmd,"bad");
    for(int cmd:{50061,50062,50063,50064,50081,50124,26}) {
        check(cmd,{});
        check(cmd,{255});
    }
    require(bool(check(26,{10,2,8,1}).board),"team standings");
    require(check(50154,{}).notice==BoardNotice::missing_draw,"no draw");
    require(check(50154,{24,1}).notice==BoardNotice::short_draw,"short draw");
    require(bool(check(50154,{24,1,24,2}).board),"draw event");
    check(50154,{24,4});
    for(int n:{1,2,1}) check(616,{10,4,8,uint8_t(n),16,uint8_t(w.icons.size()+1)});
    require(w.icons.size()==2 && w.icons.at(1)==3,"merge icons");
    require(bool(check(50071,{8,1}).bonus),"bonus");
    require(!check(50071,{255}).bonus,"broken bonus");
}
