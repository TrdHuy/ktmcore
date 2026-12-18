#include <ktmcore/state/scene.hpp>
#include "test_support.hpp"
#include <iostream>
#include <limits>
using namespace ktmcore::state;
using namespace ktmcore::serialization;
int main(int argc,char**) {
    Character c;
    c.role.set(1,1);
    c.peers[2]=std::make_shared<Entity>();
    c.peers[2]->set(1,2);
    Population pop;
    pop.monsters[3]=std::make_shared<Entity>();
    for (int command:{45016,45020,50007}) for (int64_t id:{1,2,3,4}) for(int64_t action:{2,3,8,10}) {
        Object row{{1,{id}},{2,{int64_t{11}}},{3,{int64_t{12}}},{4,{int64_t{13}}},{5,{action}}};
        if (command!=50007) row[3].second={double(13)};
        auto p=posture(command,row,c,pop);
        if (argc>1) std::cout<<bool(p)<<' '<<(p?p->x:0)<<' '<<(p?p->y:0)<<' '<<(p?p->direction:0)<<"\n";
    }
    require(c.role.number(13)==11 && c.peers.at(2)->number(14)==12,"flight");
    Object mark{{1,{int64_t{1}}},{2,{int64_t{2}}},{3,{int64_t{3}}},{4,{2.0}}};
    auto bad=mark;
    bad[3].second.data=std::numeric_limits<double>::infinity();
    require(marks({{1,{List{{bad},{mark}}}}}).size()==1,"finite duration");
    require(positions("c2_g_use_skill",mark).size()==1,"position layout");
    require(lookup("find",0,U"aá😀")->second=="a???" && lookup("rank",4,U"",1,2)->second=="4:1:2","queries");
    require(!people(111,{{1,{int64_t{-1}}}}) && people(50065,{{1,{List{}}}}),"lookup response");
    require(reputation(-132)==std::pair<int,int>{-1,-32},"reputation");
}
