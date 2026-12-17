#include <ktmcore/session/transition.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
using namespace ktmcore::state;
using namespace ktmcore::serialization;
int main(int argc,char**) {
    Schema schema{{"scmap_change",{{"int","int","int","int","int","int","int","uint"},{}}}};
    for (int64_t code=-2;code<=6;++code) for (int64_t id:{1,2}) for (int64_t map:{0,3}) {
        MapTransition change;
        Character actor;
        actor.role.set(1,1);
        actor.role.set(17,7);
        actor.peers.emplace(2,std::make_shared<Entity>());
        Population population;
        population.add(408,std::make_shared<Entity>());
        ktmcore::protocol::Trade trade;
        require(change.forced("1:8:12:13:0:1",1,actor.role) && actor.role.number(16)==7 &&
                !change.portal(1,4,3,0,0,7,true),"restore and suppress");
        auto packet=encode_message(schema,"scmap_change",{{1,{id}},{3,{map}},{4,{int64_t{1}}},{5,{int64_t{2}}},
                                                          {6,{int64_t{3}}},{7,{code}},{8,{int64_t{9}}}});
        require(bool(packet),"encode");
        auto result=change.receive(*packet,1,actor,population,trade,-1,schema);
        if (argc>1) std::cout<<result.close_revival<<" "<<change.waiting()<<" "<<result.transfer<<" "
            <<(result.rejection?result.rejection->first:0)<<" "<<bool(result.error)<<" "
            <<actor.role.number(12)<<" "<<actor.peers.size()<<" "<<population.residents.size()<<"\n";
        auto broken=change.receive(std::vector<std::uint8_t>{255},1,actor,population,trade,-1,schema);
        require(broken.malformed && broken.close_revival && !broken.transfer,"malformed reply");
        if (id==1 && code==-1 && map==3)
            require(result.transfer && result.leave && result.leave->clear_stalls && actor.role.number(15)==3,"commit");
    }
}
