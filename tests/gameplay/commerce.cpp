#include <ktmcore/gameplay/commerce.hpp>
#include "../test_support.hpp"

using namespace ktmcore::gameplay;
int main() {
    BagCatalog items{{5,{"name","icon",false}}};
    BagItem row;
    row.item = {1,5,-1,0,1,10,0,99};
    Stock stock{row};
    row.item.db = 2;
    stock.push_back(row);
    row.item.slot = 0;
    stock.push_back(row);
    auto bag = ItemGrid::inventory(2,stock,{{0,stock[1]},{2,stock[0]}},items);
    require(bag.used == 2 && bag.slots.size() == 1 && bag.slots.at(0).item.db == 2,"count and slots separately");
    WarehouseState state;
    state.rows = stock;
    state.alive = true;
    auto closed = Warehouse::screen(state,{},bag,items);
    require(!closed.reload && closed.can_move && !closed.open,"skip closed unchanged warehouse");
    const bool events[] = {false,true};
    state.reload_events = events;
    auto changed = Warehouse::screen(state,{},bag,items);
    require(changed.reload == true && changed.store.slots.size() == 1 &&
            changed.store.slots.at(99).item.db == 2,"last valid warehouse record wins");
    ExchangeState trade;
    require(!Exchange::screen(trade,1,bag,items),"closed exchange");
    trade.open = true;
    trade.mine.resize(10);
    trade.mine[9] = stock.front();
    trade.receive = 214748365;
    auto grid = Exchange::screen(trade,1,bag,items);
    require(grid && !grid->full && grid->mine.slots.contains(9) && !grid->bag.actions &&
            bag.actions && grid->tax == -21474836,"signed product and exact capacity");
    trade.mine.push_back(stock.front());
    grid = Exchange::screen(trade,1,bag,items);
    require(grid->full && grid->mine.slots.size() == 1,"preserve holes while truncating the offer");
    CharacterTravel pose;
    Motion motion;
    StallPoses::Actors players{{2,{1,pose,motion}}};
    StallPoses::Names vendors;
    motion.packet = StopPacket{};
    motion.held = true;
    StallPoses::update(vendors,{{2,"stall"}},players);
    require(pose.seated && !motion.held && motion.packet.index() == 0,"start trading immediately");
    motion.held = true;
    StallPoses::update(vendors,{{2,"stall"}},players);
    require(motion.held,"unchanged name does not interrupt input");
    StallPoses::update(vendors,{},players);
    require(!motion.held && !pose.seated && vendors.empty(),"stand after closing");
    players.at(2).hp = 0;
    motion.held = true;
    vendors[2] = "old";
    StallPoses::update(vendors,{{2,"new"}},players);
    require(motion.held && vendors.empty(),"do not interrupt a dead actor");
}
