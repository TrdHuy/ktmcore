#include <ktmcore/gameplay/merchant.hpp>
#include "../test_support.hpp"

using namespace ktmcore::gameplay;
int main() {
    Merchant m;
    std::vector<ktmcore::protocol::Item> goods(100);
    for (auto& item : goods) item.slot = -1;
    m.track(0,1);
    m.track(100,1);
    require(!m.start(9999,true,goods,2,{1,2}),"initial interval");
    goods[0].slot = 0;
    require(!m.start(10000,true,goods,2,{1,2}),"equipped items do not fill the bag");
    goods[0].slot = -1;
    require(m.start(20000,true,goods,2,{1,2},44) && m.announce(20000) &&
            !m.announce(20999) && m.announce(21000),"retry and message cadence");
    ItemSpecs items;
    auto& item = items[8];
    item.record = {"base","icon",true};
    Rating rating;
    rating.stars[0] = {"green",3};
    Stock rows(100);
    for (int i = 0; i < 5; ++i) rows[i].item = {i+1,8,-1,0,0,1,0,i};
    rows[0].item.slot = 0;
    rows[1].item.forge = 1;
    rows[2].item.site = 1;
    m.collect(rows,items,rating,2,22000);
    require(m.pending.size() == 2 && !m.announce(22000),"skip worn, enhanced and stored items");
    rows[3].params[0] = "changed";
    bool enabled = true;
    auto order = std::get<SaleOrder>(m.tick(22000,true,enabled,rows));
    require(order.sell == 5 && order.owner == 44 && order.matches(rows[4]),"discard stale snapshot");
    require(m.tick(22999,true,enabled,rows).index() == 0,"one per second");
    auto home = std::get<ReturnTrip>(m.tick(23000,true,enabled,rows));
    require(home.sort && home.map == 2 && m.returning && m.target == Position{1,2} && !enabled,
            "count all rows after return");
    m.stop();
    require(!m.target && !m.active && m.owner == -1 && m.pending.empty(),"stop clears ownership");
    require(!Merchant::below({},10) && !Merchant::below(StarScore{"blue",4},2),
            "unknown and exact threshold are protected");
    // A host rating sees each eligible row and names the queued ones.
    Merchant hosted;
    hosted.active = true;
    hosted.owner = 7;
    std::vector<ItemId> rated;
    hosted.collect(rows,items,
                   [&](const BagItem& row, const ItemSpec&) {
                       rated.push_back(row.item.db);
                       return std::optional<StarScore>(StarScore{"",row.item.db == 5 ? 2 : 9});
                   },
                   [](const BagItem& row, const ItemSpec&) { return "row "+std::to_string(row.item.db); },
                   2,100);
    require(rated.size() == 2 && hosted.pending.size() == 1 && hosted.pending[0].sell == 5 &&
            hosted.pending[0].label == "row 5" && hosted.pending[0].owner == 7 && hosted.selling,
            "host rating");
}
