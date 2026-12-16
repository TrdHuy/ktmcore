#include <ktmcore/gameplay/crystals.hpp>
#include "../test_support.hpp"
using namespace ktmcore::gameplay;
int main() {
    Crystals c;
    Upgrades data;
    std::vector<ItemId> ids;
    for (int index = 2; index <= 25; ++index) {
        auto& stone = data.items[index];
        stone.genre = 18;
        stone.detail = stone.particular = 1;
        stone.level = index/2;
        stone.binding = index%2;
        stone.value = 5LL << stone.level;
        ids.push_back(index);
    }
    require(c.configure("UICrystalStoneSynthesis",{},data,ids) &&
            !c.accepts_window("UICrystalStoneSynthesis",true,false,true),"enhancement guard");
    Stock goods(2);
    goods[0].item = {1,2,-1,0,0,1,1,0};
    goods[1].item = {2,2,-1,0,0,1,0,1};
    UpgradeSession session;
    session.owner = 7;
    session.goods = goods;
    session.money = 2;
    c.sync(session,data);
    c.bound = false;
    c.add(goods[0],data);
    c.add(goods[1],data);
    auto view = c.view(data);
    require(view.products[0].source.item.id == 5 && view.products[0].unbound &&
            view.products[0].chance == "100%" && c.order(data).request->order.currency == 1,
            "bound material changes product id but not preview flag or currency");
    CrystalIntent action{CrystalIntent::combine,7,0,0,false,{},view.keys};
    require(c.current(action,7,goods,data),"fresh order");
    ++goods[1].item.count;
    require(!c.current(action,7,goods,data) && !c.current(action,6,goods,data),"stale or foreign order");
    c.remove(0);
    c.remove(1);
    require(!c.view(data).products.empty() && !c.order(data).request,"last removal keeps preview only");
    auto& gear = data.items[50];
    gear.record.equipment = true;
    gear.detail = 17;
    gear.make_cost = 100000000;
    BagItem row;
    row.item = {4,50,-1,0,0,1,0,0};
    row.expires = "expires";
    require(!Crystals::refined(row,gear,1,86400000) &&
            Crystals::refined(row,gear,0,30LL*86400000) == -43165,"expiry guard and signed 32-bit product");
    gear.detail = 1;
    gear.level = 7;
    row.params[3] = "1";
    require(Crystals::refined(row,gear,0,0) == 100000,"ordinary refined equipment");
    c.configure("UISplitEquipCrystalStones",std::array{3,100},data,ids);
    data.steps = {{3,700}};
    row.item.forge = 3;
    require(c.add(row,data).empty() && c.order(data).request->order.currency == -1 &&
            c.preview == std::vector<ItemId>{12,12},"split ignores one-unit remainder");
    c.complete();
    require(c.slots.contains(0) && c.view(data).products.empty(),"gear retained after splitting");
}
