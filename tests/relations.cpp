#include <ktmcore/state/relations.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::state;
int main(int argc,char**) {
    require(camp_enemy(0,1) && !camp_enemy(0,-1) && !camp_enemy(0,1,10),"camps");
    for (int mine=0; mine<7; ++mine) for (int other=0; other<7; ++other)
    for (int flags=0; flags<256; ++flags) {
        Allegiance me{Mode(mine),5,1,1,1,1};
        Allegiance peer{Mode(other),flags&1,flags&2?1:2,flags&4?1:2,flags&8?1:2,flags&16?1:2};
        auto r=relation(me,peer,flags&32,flags&64,flags&128);
        if (argc>1) std::cout<<int(r.kind)<<' '<<r.enemy<<' '<<r.attackable<<'\n';
        require(!r.attackable || r.enemy,"attackable must be enemy");
    }
    require(allegiance({{6,{int64_t{9}}},{8,{int64_t{3}}}}).family==3 &&
            describe({{2,{std::string{"peer"}}}}).name=="peer","role fields");
    std::vector<Player> players{{1,{800,0},true,true,true},{2,{799.5f,0},true,true,true},
                                {3,{0,0},true,false,false},{4,{850,0},true,true,true}};
    require(nearest_enemy({},players,true)->id==1 && candidate({},players,4,true,true,false)->id==4 &&
            candidate({},players,3,false,false,true)->id==3,"candidate");
    players[1].point.x=799;
    require(nearest_enemy({},players,true)->id==2 && !candidate({},players,2,false,false,false),"range");
    Nearby slots;
    std::vector<Peer> peers;
    for (int i=1;i<=12;++i) {
        Peer p;
        p.id=i;
        p.record.x=100-i;
        p.actor=p.record;
        p.relation={Kind::danger,true,false};
        peers.push_back(p);
    }
    auto near=slots.refresh({},peers);
    require(near.size()==10 && near.back().id==10,"capacity");
    peers.erase(peers.begin()+2);
    peers[0].hp=9;
    near=slots.refresh({},peers);
    require(near[2].id==11 && near[3].id==4 && near[0].hp!=9,"stable slots");
    peers[0].actor=Position{1600,0};
    near=slots.refresh({},peers);
    require(near[0].id==1 && near[0].hp==9,"expired entry re-added");
    peers[0].same_record=false;
    peers[0].record.x=89;
    peers[1].actor.reset();
    auto close=closest({},peers);
    require(close.size()==4 && close[0].id==12 && close[1].id==1 && close[2].id==11,"ties");
    require(alive(false,1,{}) && !alive(false,1,0) && !alive(true,1,1),"alive");
}
