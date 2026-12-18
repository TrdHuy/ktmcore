#include <ktmcore/gameplay/consumables.hpp>
#include "../test_support.hpp"

using namespace ktmcore::gameplay;
using ktmcore::protocol::Item;

int main() {
    Products items{{1,{"T",{},true,false,1,2}}, {2,{"U",{},true,false,4,1}},
                   {3,{"V",{},false,true,3,3}}, {4,{"W",{},false,false,{},{}}}};
    std::vector<Item> goods{{10,1,0,0,0,0,1,0},{11,1,0,0,0,4,0,1},
                            {12,2,0,0,0,1,0,2},{13,3,0,0,0,1,1,3}};
    SupplyConfig config{true,true,{1,2},{45,50}};
    Vitals vitals{{459,500},{1000,1000}};
    Consumables c;
    require(!c.tick(0,&config,{},items,false,&vitals), "unavailable goods");
    auto r = c.tick(0,&config,goods,items,false,&vitals);
    require(r && r->uses == std::vector<std::vector<ItemId>>{{13},{11,12}}, "food and medicines");
    require(!c.tick(999,&config,goods,items,false,&vitals), "interval");
    require(c.tick(2000,&config,goods,items,true,&vitals)->uses.size() == 1, "food buff");
    auto empty = c.tick(4000,&config,Goods{},items,false,&vitals);
    require(empty && empty->messages.size() == 2 && empty->messages[1] == "Không tìm thấy T, U!", "missing");
    require(c.tick(6000,&config,Goods{},items,false,&vitals)->messages.empty(), "throttle warnings");
    QuickItems q;
    QuickSlots slots{1,-1};
    auto first = q.tick(1,&slots,goods,items,true,{},0);
    require(first.entries && first.entries->front().count == 4, "sum stacks");
    require(q.choices(goods,items).size() == 3 && q.use(1,goods,items,true).use == 10,
            "manual use matches the first stack even when its count is zero");
    require(!q.use(1,goods,items,false).warning.empty(), "disabled");
    goods[1].count = 3;
    auto flash = q.tick(1,&slots,goods,items,true,{},1000);
    require(flash.entries && flash.entries->front().flash, "sampled decrease");
    auto select = std::array{QuickEvent{2,3,false,1}};
    q.tick(1,&slots,goods,items,true,select,1100);
    require(slots[1] == 3 && q.tick(1,&slots,goods,items,true,{},6100).save, "save after five seconds");
    q.tick(1,&slots,goods,items,true,select,6200);
    require(!q.tick(2,&slots,goods,items,true,{},11200).save, "role change cancels save");
}
