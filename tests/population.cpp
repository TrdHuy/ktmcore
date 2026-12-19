#include <algorithm>
#include <ktmcore/state/population.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::state;
using namespace ktmcore::serialization;
static Record make(int64_t id,int64_t hp=3) {
    return std::make_shared<Entity>(Object{{1,{id}},{2,{id+100}},{4,{id+300}},{9,{hp}},{11,{id+400}}});
}
int main(int argc,char**) {
    Population pop;
    Schema schema{{"new_goods_pack_data",{{"-","long","-","-","long"},{}}},
                  {"npcrole",{{"long","long"},{}}}};
    require(!pop.receive(147,Bytes{16,2,40,5},1,schema,{4}) &&
            !pop.receive(147,Bytes{16,2},1,schema,{5}) &&
            pop.receive(147,Bytes{16,2,40,5},1,schema,{5}),"drop catalog");
    require(pop.receive(408,Bytes{8,3,16,4},1,schema,{}) &&
            pop.receive(408,Bytes{8,3,16,5},1,schema,{}) && pop.residents.at(3)->number(2)==4,"npc duplicate");
    // NPC 0 is the first actor allocated by the server, and ProtoBuf omits
    // its default tag 1. A positive, present template ID still identifies it.
    require(pop.receive(408,Bytes{16,6},1,schema,{}) &&
            pop.residents.contains(0) && pop.residents.at(0)->number(2)==6,"NPC zero actor");
    require(!pop.receive(408,Bytes{},1,schema,{}) && !pop.receive(408,Bytes{16,0},1,schema,{}),"missing/invalid template");
    pop.remove(409,"0:1",1);
    require(!pop.residents.contains(0),"NPC zero removal");
    pop.clear();
    pop.watch=401;
    pop.add(122,make(1));
    pop.remove(127,"1:9",1);
    pop.add(122,make(1));
    pop.add(408,make(2));
    pop.add(50039,make(3));
    pop.add(50050,make(4));
    pop.remove(50040,"3:9",1);
    auto first=pop.drain();
    require(first && first->observed.size()==2 && first->units.size()==1,"immediate npc");
    pop.mark({{401,3},{103,4},{304,7}},{{102,5}});
    require(pop.residents.at(2)->task==5 && !pop.monsters.at(1)->task,"task before spawn");
    for (int frame:{1,5,5,6,10,10,14,15}) {
        auto id=pop.advance_monsters(frame);
        pop.advance_objects(frame);
        auto s=pop.drain();
        if (argc>1) std::cout<<id<<" "<<pop.stage.live.size()<<" "<<pop.plants.live.size()<<" "
            <<pop.areas.live.size()<<" "<<(s?s->units.size():0)<<"\n";
    }
    require(!pop.plants.live.at(3)->task && pop.stage.live.contains(1),"preserve slot");
    pop.mark({{401,3},{103,4},{304,7},{102,6}});
    require(pop.revision==1 && pop.stage.live.at(1)->task==3 && pop.areas.live.at(4)->task==7,"broadcast");
    auto death=pop.stage.loaded({1,2,3,4,10,"",-1,-1});
    require(death && pop.monsters.at(1)->number(9)==3 && pop.stage.live.at(1)->number(9)==0,"isolated death");
    pop.remove(50040,"3:1",1);
    pop.add(50039,make(3));
    pop.advance_objects(20);
    require(pop.plants.serial==2 && !pop.plants.live.at(3)->task,"new lifetime");
    pop.clear();
    require(pop.plants.serial==2 && pop.stage.live.empty() && !pop.drain(),"clear");

    RoleQueue queue;
    auto actor=make(7);
    queue.pending.push_back(actor);
    queue.remove(7);
    queue.pending.push_back(actor);
    actor->set(16,25);
    require(!queue.advance(5,0).spawn && queue.advance(10,0).spawn->number(16)==25,"shared spawn");
    auto move=queue.loaded({7,1,2,3,2,"path",5,6,8},actor,true,0);
    require(move && move->moving && move->x2==-1 && actor->number(51)==8,"path");
    auto dead=queue.loaded({7,0,0,0,10,"",0,0},actor,false,10);
    require(dead && dead->dead && queue.advance(11,3009).leave.empty() &&
            queue.advance(12,3010).leave.size()==1,"bot death");

    Drops drops;
    for (int64_t id:{1,1,2,3,4,5,6,7,8,9}) drops.pending.push_back(make(id-100));
    drops.remove(3);
    for (int t=0;t<90;++t) {
        drops.advance(t,t,t>=45?60000:0);
        if (argc>1) {
            for (int i=1;i<=9;++i) std::cout<<drops.live.contains(i);
            std::cout<<'\n';
        }
    }
    require(drops.live.empty(),"expiry");
    require(!drops.slot_ids().empty() && std::none_of(drops.slot_ids().begin(),drops.slot_ids().end(),
            [](auto slot){return slot.has_value();}),"slots stay for reuse");
    Drops reuse;
    for (int64_t id:{1,2,3}) reuse.pending.push_back(make(id-100));
    for (int t=0;t<15;t+=5) reuse.advance(t,t,0);
    reuse.remove(1);
    reuse.pending.push_back(make(4-100));
    reuse.advance(15,15,0);
    require(reuse.slot_ids()[0]==4 && reuse.slot_ids()[1]==2,"latest vacancy first");
    Drops again;
    again.pending.push_back(make(7-100));
    again.advance(0,0,0);
    again.pending.push_back(make(7-100));
    again.advance(5,5,60000);
    require(again.expired==Keys{7} && again.live.contains(7),"expired and reappeared");
    again.advance(6,6,0);
    require(again.expired.empty(),"expired list resets");
}
