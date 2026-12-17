#include <ktmcore/state/crowd.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::state;
int main(int argc,char**) {
    Crowd c;
    Unit npc{UnitKind::npc,1,4,"",0,0,5};
    c.reset(true);
    c.replace({npc});
    for (int x=-3;x<=3;++x) for (int y=-3;y<=3;++y) {
        Position hero{float(x),float(y)};
        c.watch(1,hero,0,0.4);
        for (int t:{0,199,200,399,400}) {
            c.orient({-hero.x,-hero.y},t);
            if (argc>1) std::cout<<c.heading(npc)<<"\n";
        }
    }
    c.turn_for(1,4,100,50);
    c.orient({},149);
    require(c.heading(npc)==4,"turn");
    c.orient({},150);
    require(c.heading(npc)==5,"base");
    ActorKey actor{UnitKind::npc,1,4};
    std::vector<Visible> items{{actor,"4/0/stand",false}};
    auto request=c.next(items);
    require(request && !c.next(items),"one request");
    c.reset(true);
    require(!c.complete(*request,true),"stale");
    request=c.next(items);
    require(c.complete(*request,true) && !c.next(items),"loaded");
    items[0].clip="4/2/walk";
    auto change=c.next(items);
    require(change && c.previous(actor)=="4/0/stand","last pose");
    require(c.complete(*change,false) && c.fallback("4/2/walk"),"unavailable");
    c.retire(actor);
    require(c.previous(actor).empty(),"retire");
    require(Crowd::facing({10,0},{0,0})==6 && Crowd::facing({0,10},{0,0})==4 &&
            Crowd::facing({-10,0},{0,0})==2 && Crowd::facing({0,-10},{0,0})==0,"facing");
    Crowd host;
    host.restore(true,7,"",{"a"},{"b"},{{actor,"a"}});
    std::vector<Visible> shown{{actor,"c"}};
    auto ask=host.next(shown);
    require(ask && ask->clip=="c" && ask->generation==7 && host.previous(actor)=="a" &&
            host.loaded().contains("a"),"restore");
}
