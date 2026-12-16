#include <ktmcore/protocol/inventory.hpp>
#include "test_support.hpp"

using namespace ktmcore::protocol;

int main() {
    Item item{5,10,-1,0,0,7,0,9};
    ItemCheck expected{5,10,7,0,9,{},3};
    require(sale(2,2,2,5,item,true) == "2:5", "confirmed snapshot");
    require(sale(2,2,1,5,item,true).empty() && sale(2,2,2,5,item,false).empty(), "changed snapshot");
    require(modify(2,2,item,expected,Action::split,false,3) == "2:6:5:10:-1:0:4:9:3", "split");
    require(modify(2,2,item,expected,Action::split,false,7).empty(), "invalid split");
    require(modify(2,2,item,expected,Action::equip,false).empty(), "confirm binding");
    require(modify(2,2,item,expected,Action::equip,true) == "2:1:5:10:3:0:1:9:", "equip");
    require(modify(2,2,item,expected,Action::discard,true) == "2:0:5:10:-1:0:7:9:", "discard");
    item.index++;
    require(!current(2,item,expected), "moved");
    item.index--;
    item.slot = 116;
    expected.worn = Worn{2,116,0};
    require(modify(2,2,item,expected,Action::unequip,false) == "2:2:5:10:1116:0:1:-1:", "secondary");
    item.slot = 117;
    expected.worn->slot++;
    require(!current(2,item,expected), "bad slot");
    require(!appearance(1,1,-1,{}) && !appearance(1,2,6,{}), "invalid gear");
    require(appearance(1,1,6,{})->local, "local appearance");
    auto gear = appearance(1,2,-1,Art{3,7,2,1});
    require(gear && gear->index == 1 && gear->art->item == 7 && gear->weapon, "weapon");
}
