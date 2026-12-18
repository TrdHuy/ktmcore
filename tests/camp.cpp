#include <ktmcore/state/camp.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::state;
static Record point(int id,int x) {
    auto p=std::make_shared<Entity>();
    p->set(1,id);
    p->set(2,20016);
    p->set(4,x);
    return p;
}
int main(int argc,char**) {
    FieldObjects points;
    points.pending={point(1,30),point(2,10),point(3,10)};
    for (int f:{0,5,10}) points.advance(f);
    Camp c;
    for (int t:{1,10,2000,2001,4001,6001,8001,10001,12001}) {
        if (t==8001) points.live[2]=point(2,4);
        auto id=c.choose(t,{},points);
        if (argc>1) std::cout<<id<<'\n';
    }
    c.reset(1);
    require(c.tick(14001,true,true,false,{},points,false)==CampStep::start && c.target==2,"choose");
    require(c.tick(14002,true,true,false,{},points,true)==CampStep::approach,"walk");
    require(!c.showing(),"bar not shown yet");
    require(c.tick(15000,true,true,true,{},points,false)==CampStep::none && c.showing() &&
            c.tick(15001,true,true,false,{},points,false)==CampStep::none &&
            c.tick(16000,true,true,false,{},points,false)==CampStep::none &&
            c.tick(16001,true,true,false,{},points,false)==CampStep::restart && !c.showing(),"restart");
    CampContext info;
    info.invite=true;
    info.group=1;
    info.wine=true;
    info.nearby={{2,-1},{3,3}};
    info.zone=true;
    info.goods=std::vector<Supply>{{1,1,1,48},{2,2,1,51}};
    auto r=c.support(1,info);
    require(r.invites==Keys{2} && r.wine==2,"support");
    info.goods->clear();
    require(!c.support(2000,info).missing && c.support(2001,info).missing &&
            !c.support(4001,info).missing,"notice");
    Loot loot;
    auto row=point(5,0);
    row->set(3,200);
    row->set(2,5);
    auto pass=[](Position){return true;};
    auto walk=loot.order(row,{},pass);
    require(walk.walk && walk.walk->x==155 && loot.current({{5,row}}) && !loot.current({{5,point(5,0)}}),"approach");
    require(loot.order(row,{150,0},pass).take==5 && !loot.current({{5,row}}),"pickup");
    require(loot.order(row,{},[](Position){return false;}).warning,"blocked");
}
