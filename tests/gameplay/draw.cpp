#include <ktmcore/gameplay/draw.hpp>
#include "../test_support.hpp"
using namespace ktmcore::gameplay;
int main() {
    Calendar::Catalog items{{1,{{"box","",false},-1,false}}};
    std::array<Blessing::Record,2> records{{{"1_2","first","",{},{}},
                                           {"1_2","last","thing",{{1,3},{2,5}},{{4,5},{1,2}}}}};
    auto blessing = Blessing::describe("1_2",records,{{1,"buff"}},items,"fallback");
    require(blessing.word == "last" && blessing.buffs == "buff (Cấp 3)" && blessing.awards.size() == 1 &&
            blessing.awards[0].source.item.binding == 1 && blessing.awards[0].icon == "fallback",
            "last matching prayer and known rewards");
    Prayer p;
    p.apply(0,"1_2",0,0,22);
    require(p.selected == 2 && p.target == 94,"restore partial blessing");
    p.apply(1,"",3,2,28);
    for (int i = 0; i < 1000 && p.rolling; ++i) p.step(.016);
    require(!p.rolling && p.angle() == 172,"stop on the server sign");
    p.apply(0,"1_2_3_4_5",0,0,12);
    require(p.selected == -1 && p.angle() == 0,"completed blessing");
    PrizeDraw d;
    std::vector<DrawPrize> data(28,{1,3,2});
    require(!d.receive({},-1,std::array{0},items,2) && !d.warning.empty(),"requires 28 slots");
    require(d.receive(data,-1,std::array{0},items,2) && d.begin && d.request(1,3) &&
            !d.request(1,3) && !d.choices,"one request before confirmation");
    require(d.receive({},1,std::array{1,57},items,2) && d.remaining == 57,"two rounds");
    for (int i = 0; i < 57; ++i) require(d.step(2),"only one step per frame");
    require(d.index == 1 && d.claim && !d.running() && d.request(2,0),"server slot controls claim");
    require(d.receive({},1,std::array{2},items,2) && d.history.size() == 1 && d.history[0].quantity == 3 &&
            d.history[0].source->item.count == 1,"display quantity and tooltip stack are distinct");
}
