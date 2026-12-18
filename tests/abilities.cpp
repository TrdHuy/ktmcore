#include <ktmcore/state/abilities.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::state;
using namespace ktmcore::serialization;
int main(int argc,char**) {
    Character who;
    who.role.set(1,1);
    Population pop;
    who.peers[2]=std::make_shared<Entity>();
    pop.monsters[3]=std::make_shared<Entity>();
    pop.residents[4]=std::make_shared<Entity>();
    who.bots[5]=std::make_shared<Entity>();
    for (int64_t id:{1,2,3,0x7f000004,5,6}) for (int64_t active:{1,1,0,0,1,-1}) {
        auto outcome=buff(who,pop,{{1,{id}},{2,{int64_t{7}}},{7,{active}},{8,{std::string("note")}}});
        if (argc>1) std::cout<<bool(outcome)<<" "<<(outcome && outcome->resident)<<" "
             <<effects(who.role,36).size()<<" "<<effects(*who.peers[2],36).size()<<" "
             <<effects(*pop.monsters[3],14).size()<<"\n";
    }
    require(effects(who.role,36).front().text=="note" && !effects(*who.peers[2],36).front().text,"private text");
    Object skill{{2,{int64_t{7}}},{3,{int64_t{255}}},{6,{int64_t{2}}}};
    require(level(skill)==1 && abilities(who.role,45000,{{1,{int64_t{4}}},{2,{List{{skill}}}}}),"learn");
    require(abilities(who.role,45011,{{1,{int64_t{7}}},{2,{int64_t{100}}},{3,{int64_t{10}}}}),"change");
    auto current=[&] {return std::get<Object>(std::get<List>(who.role.fields.back().second.data)[0].data);};
    require(cooling(current(),109) && !cooling(current(),110),"cooldown boundary");
    require(abilities(who.role,45024,{}," 7 :x") && cooling(current(),109),"exclusion");
    require(abilities(who.role,45024,{},"") && !cooling(current(),109),"reset");
    require(cooldown_over({{2,{int64_t{8}}},{3,{int64_t{2}}}},10),"local ticks");
}
