#include <ktmcore/gameplay/bag.hpp>
#include "../test_support.hpp"
using namespace ktmcore::gameplay;

int main() {
    BagCatalog items{{1,{"one","a",true}},{2,{"two","b",false}}};
    Stock goods{{{12,2,-1,0,0,5,0,3}},{{11,1,-1,0,0,1,1,0}},{{13,2,-1,0,0,3,1,1}},
                {{14,2,0,0,0,1,1,2}},{{15,1,-1,0,0,1,1,2}},{{16,4,-1,0,0,1,1,2}}};
    auto live = BagGrid::stock(goods,items);
    require(live.size() == 3 && live[0].item.db == 11 && live[1].item.db == 13,
            "last indexed row wins before filtering catalog");
    Submission s;
    s.open({50079,true,"tag","title","message","detail"},goods,items);
    require(!s.submit().warning.empty(), "equipment required");
    s.put(11);
    s.put(13);
    s.put(12);
    auto order = s.submit();
    require(order.gear && order.gear->item.db == 11 && order.rows.size() == 1 &&
            order.rows[0].item.db == 12, "gear form replaces first material");
    require(s.view({"a","b"}).bag.empty(), "old material hidden until sync");
    s.sync(goods);
    require(s.view({}).bag.size() == 1, "reconcile");
    ForgeSelection::Slots slots{{0,12}};
    ForgeEvent e;
    e.owner = 51;
    e.action = ForgeEvent::submit;
    e.selection = ForgeSelection::snapshot(11,slots,live,1);
    require(e.check(51,goods,items,11,slots,1) && !e.check(52,goods,items,11,slots,1), "owner");
    goods[0].params[3] = "new";
    require(!e.check(51,goods,items,11,slots,1), "stale parameters");
    goods[0].item.id = 1;
    s.sync(goods);
    require(!s.submit().warning.empty() && s.view({}).placed.size() == 1, "changed identity");
    s.remove(-1);
    require(s.view({}).placed.empty(), "return gear");
}
