#include <ktmcore/gameplay/buffs.hpp>
#include "../test_support.hpp"
using namespace ktmcore::gameplay;
int main() {
    Leader leader;
    require(leader.observe({20.9f,25}) && !leader.observe({39.9f,26}) &&
            leader.sample == Position{39,26}, "pixel refresh without grid change");
    BuffCatalog catalog{{3,{"a","b","c","d",false,11}},{4,{"e","f","g","h",true,12}}};
    Effects magic;
    Buffs buffs;
    magic.monster_rank(1,1,60);
    magic.monster_rank(2,1,60);
    std::array entries{BuffEvent{3,0,0,3200,1,1},BuffEvent{4,0,0,-1,2,1}};
    Leader::restore_buffs(1,catalog,entries,0,60,buffs,magic);
    require(magic.attached() == 3 && !magic.request(72,"Aura",0).empty(), "other owner retained");
    require(!buffs.slots().empty(), "slots include waiting entries");
    for (int i = 0; i < 5; ++i) require(buffs.visible(i*100).empty(), "initial delay");
    auto live = buffs.visible(500);
    require(live.size() == 2 && live[0].timer == "0:01" && live[1].timer.empty(), "whole seconds");
    buffs.receive(catalog,{3,11,500,3800,3,1},500);
    require(buffs.visible(500)[0].level == 1 && buffs.visuals[11] == 4300, "stable label level");
    require(buffs.visible(3500).size() == 1 && buffs.visuals.contains(11), "visual independent");
    buffs.receive(catalog,{4,12,0,0,1,0},3501);
    require(buffs.visible(4300).empty() && buffs.visuals.empty(), "removal");
}
