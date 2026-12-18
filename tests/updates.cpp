#include <ktmcore/state/updates.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::state;
using namespace ktmcore::serialization;
int main(int argc,char**) {
    Character c;
    c.role.set(1,1);
    c.role.set(5,2);
    c.peers[2]=std::make_shared<Entity>();
    c.peers[2]->set(1,2);
    for (int command:{50070,50122,50133,50130,50055,50056,138,170,141})
    for (auto text:{"1:2","2:3","1: 4 :3","1:3:4","1:4:5:6","1:6:7:8:9:10",
                    "2:0:1:2:3:4","2:3:4:5:6:x","1:2147483648","1:9223372036854775807",
                    "1:-9223372036854775808","1:0:0:0:7","0:0:0","-1:1","bad","1::3"}) {
        auto changes=c.text(command,text);
        if (argc>1) {
            for (auto key:{5,6,7,8,9,22,23,24,32,38,39,40,41,44,46,47,60,62,64})
                std::cout<<c.role.number(key)<<' ';
            for (auto key:{6,8,24,38,39,60,62,64}) std::cout<<c.peers.at(2)->number(key)<<' ';
            std::cout<<changes.gains.size()<<" "<<bool(changes.portrait)<<"\n";
        }
    }
    // GM flag: the first field is ignored, the second must be an int32.
    c.text(213,"x:1");
    require(c.role.number(43)==1,"gm flag ignores role id");
    for (auto bad:{"1:2:3","1","1:y","1:2147483648"}) c.text(213,bad);
    require(c.role.number(43)==1,"gm flag rejects malformed input");
    c.text(213,"9: 0 ");
    require(c.role.number(43)==0,"gm flag cleared");
    c.text(50131,"1:2",{2});
    c.text(50131,"1:2",{2});
    require(c.titles().size()==1,"unique title");
    c.text(50131,"-1:2",{2});
    require(c.titles().empty(),"removed title");
    Object update{{1,{int64_t{1}}},{2,{int64_t{3}}},{3,{int64_t{5}}}};
    require(c.apply(50003,update) && c.role.number(4)==3 && c.role.text(31)=="-1_0","school");
    require(c.apply(166,update) && c.role.number(18)==5,"life");
    require(!c.relocate("1:4:-1:3") && c.relocate("2:4:5:6") && c.peers.at(2)->number(14)==5,"relocate");
    c.bots[7]=std::make_shared<Entity>();
    c.bots[7]->set(16,9);
    c.peers.at(2)->set(16,9);
    c.role.set(16,9);
    for (auto bad:{"","0","-2","2:1","x","2147483648"}) require(!c.fall(bad),"fall id");
    require(c.fall("99")==99 && c.role.number(16)==9,"unknown actor");
    for (auto id:{"1","2","7"}) require(c.fall(id).has_value(),"fall");
    require(!c.role.number(16) && !c.peers.at(2)->number(16) && !c.bots.at(7)->number(16),"fallen");
    Population pop;
    auto monster=std::make_shared<Entity>();
    monster->set(1,3);
    monster->set(9,5);
    pop.add(122,monster);
    pop.advance_monsters(5);
    require(monster_health(pop,3,0) && !monster_health(pop,3,5) &&
            pop.stage.live.at(3)->number(9)==0 && monster->number(9)==5,"fallen actor");
    require(c.refresh({{1,{int64_t{1}}},{5,{int64_t{9}}}},pop)==Refresh::local &&
            c.role.number(16)==9,"refresh life");
    Hotkeys keys;
    keys.change(c.role,"a","2_0",50);
    keys.change(c.role,"b",{},60);
    require(keys.toggle(c.role)->second=="2_1" && keys.due(c.role,1049).empty(),"debounce");
    require(keys.due(c.role,1050).front().second=="2_1" && keys.due(c.role,1060).front().second=="b","order");
}
