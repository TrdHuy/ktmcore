#include <ktmcore/session/world_login.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
int main(int argc,char**) {
    const std::string one="1:1$0$2$a$4$5$1_2_3_4_5",two=one+"|2$0$1$b$2$4$_";
    for (int scenario=0;scenario<12;++scenario) {
        Receiver receiver;
        WorldLogin login;
        auto auth=login.authorize({"u","a","0","sample",123},1,10,"client");
        require(auth && auth->command==20,"auth request");
        auto serial=login.revision();
        require(!login.receive(receiver,serial+1,20,"u:a:ticket:1",0).packet,"stale auth");
        std::string sent="20,";
        auto step=login.receive(receiver,serial,20,scenario==1?"invalid":"u:a:ticket:1",0);
        if (step.packet) {
            require(step.packet->command==100 && step.reconnect_ms==150,"replace auth link");
            sent+="100,";
            step=login.receive(receiver,serial,100,scenario==2?"-2":scenario==3?"bad":"42:extra",10);
        }
        if (step.packet) {
            require(step.packet->command==101,"list");
            sent+="101,";
            step=login.receive(receiver,serial,101,scenario==4?"-2":scenario==5?"1:bad":scenario>=6?"0":one,11);
        }
        if (step.packet) {
            require(step.packet->command==40000,"villages");
            sent+="40000,";
            step=login.receive(receiver,serial,40000,scenario==6?"":scenario==7?"bad":"1:2",12);
        }
        bool ok=step.success;
        bool created=false;
        if (ok && scenario>=8) {
            auto next=login.create(scenario==8?2:1,"b",2);
            if (next) {
                require(next->command==102,"create");
                sent+="102,";
                auto result=login.receive(receiver,serial,102,scenario==9?"-3":scenario==10?"1:bad":two,13);
                created=result.success;
            }
        }
        if(argc>1) std::cout<<scenario<<" "<<ok<<" "<<created<<" "<<login.role()<<" "<<login.roster().rows().size()
            <<" "<<login.locations().size()<<" "<<sent<<"-\n";
        if (scenario==11) require(created && login.role()==2 && login.choose(0) && login.role()==1,"choose newly created or old");
    }
}
