#include <ktmcore/session/world_login.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
int main(int argc,char**) {
    for (bool redirected:{false,true}) for (std::string reply:{"","-2","-11006","-11007","-10","bad","18:ok"}) {
        Receiver r;
        WorldLogin login;
        r.routes.home=1000;
        r.routes.forwards["127.0.0.1:5"]=2000;
        require(bool(login.authorize({"u","a","1","sample",1},1,10,"client")),"authorize");
        auto serial=login.revision();
        (void)login.receive(r,serial,20,"u:a:ticket:1",0);
        (void)login.receive(r,serial,100,"15",1);
        require(login.receive(r,serial,101,"1:1$0$2$a$4$5$1_2_3_4_5",2).success,"selected");
        r.world.bind({{1,{int64_t{1}}}});
        r.world.items.insert(12);
        require(r.world.goods.storage.replace(0,{{{1,{int64_t{1}}}}}),"bag");
        require(r.world.goods.storage.replace(1,{{{1,{int64_t{2}}}}}),"warehouse");
        r.world.icons[1]=1;
        r.context.active=true;
        if (redirected)
            require(r.route.receive({16,1,24,2,56,3,66,9,49,50,55,46,48,46,48,46,49,72,5},1,r.routes),"redirect");
        login.interrupted(r);
        require(!r.context.active && r.world.icons.empty() && r.world.items.contains(12),"transient state");
        require(r.world.goods.storage.rows(0).size()==1 && r.world.goods.storage.rows(1).empty(),"only bag retained");
        require(r.world.character.role.number(1)==1 && login.revision()!=serial,"retain role and cancel stale reads");
        auto request=login.reconnect(r);
        require(request && request->command==100,"reconnect");
        require(!login.receive(r,serial,100,"21",0).success,"stale token ignored");
        auto step=login.receive(r,login.revision(),100,reply,4);
        int calls=1;
        if (step.packet) {
            require(step.packet->command==100 && step.reconnect_ms==2500,"home delay");
            step=login.receive(r,login.revision(),100,"22",5);
            ++calls;
        }
        if(argc>1) std::cout<<redirected<<" "<<calls<<" "<<step.success<<" "<<r.resumable<<" "
            <<r.world.character.role.number(1)<<" "<<r.route.local_port(r.routes)<<"\n";
        if (step.success) require(r.pulse.heart.token()==(calls==2?22:18),"renew token");
    }
}
