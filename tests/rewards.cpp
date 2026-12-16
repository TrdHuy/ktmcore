#include <ktmcore/session/world.hpp>
#include <ktmcore/serialization/layouts.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
using namespace ktmcore::serialization;
int main(int argc,char**) {
    auto schema=build_schema({{"gift","int int text",{}},{"total_day_login_series","*gift text bool int int",{}},
        {"level_up_gift_config","*gift *int",{}},{"every_day_on_line_event","text bool *step int int text",{}},
        {"step","int int *gift",{}},{"seven_days_login","*week text bool int int text",{}},
        {"week","*gift int int",{}},{"card","int text",{}},{"config_card","*card",{}},
        {"yue_ka_data","bool int text int config_card int text",{}},
        {"rechage_acitivty","- - - day",{}},{"day","*gift text",{}}});
    require(schema.has_value(),"schema");
    World world;
    world.bind({{1,{int64_t{1}}},{5,{int64_t{5}}}});
    auto& rewards=world.rewards;
    for (int kind:{541,543,553,634,637,850}) {
        require(rewards.open(kind,1).has_value(),"open");
        Bytes data;
        switch (kind) {
        case 541:data={16,1,26,4,8,1,16,1,32,3};break;
        case 543:data={10,4,16,1,24,1,24,1,32,1};break;
        case 553:data={10,4,8,1,16,1,24,1,32,3};break;
        case 634:data={10,4,8,1,16,1,16,0};break;
        case 637:data={34,11,10,4,8,1,16,1,18,3,'1',':','2'};break;
        case 850:data={8,1,16,1,26,1,'0',42,4,10,2,8,1};break;
        }
        auto e=world.receive({kind,data},*schema,true,100);
        require(e.handled && rewards.replied==kind && e.reward.publish,"response");
        auto request=rewards.claim(1,1,27);
        for(int stage=0;stage<3;++stage) {
            if (stage==1) {
                std::string reply=kind<=543?"1:1:1:3:4,2":kind==553?"0:1:1":kind==634?"1:1":kind==637?"1:27:2":"1:0";
                auto result=world.receive({kind+1,Bytes(reply.begin(),reply.end())},*schema,true,200);
                require(result.handled,"ack");
            }
            (void)rewards.advance(stage==2?7200:100+stage*100,-1);
            if (argc>1) std::cout<<kind<<" "<<stage<<" "<<bool(request)<<" "<<rewards.rows().size()<<" "
                <<(rewards.rows().empty()?-1:rewards.rows().front().state)<<" "<<rewards.rolling()<<"\n";
        }
    }
    require(!rewards.open(542,1),"invalid page");
}
