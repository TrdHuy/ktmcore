#include <ktmcore/protocol/commerce.hpp>
#include "test_support.hpp"
#include <iostream>

using namespace ktmcore::protocol;
using namespace ktmcore::serialization;
namespace {
Object offer(std::int64_t id, std::int64_t count = 1) {
    return {{1,Value{id}},{2,Value{std::int64_t{5}}},{9,Value{count}}};
}
Object stall(std::int64_t owner) {
    return {{2,Value{owner}},{5,Value{List{Value{offer(3,4)}}}},
            {6,Value{Object{{3,Value{std::int64_t{40}}}}}}};
}
Object tab() {
    return {{2,Value{std::int64_t{8}}},{3,Value{List{Value{offer(3)}}}},{8,Value{List{Value{offer(2,3)}}}}};
}
} // namespace

int main(int argc, char**) {
    Stalls stalls;
    require(!stalls.request(1,{.action=2},false).body, "requires inventory");
    stalls.inventory(1,stall(1));
    require(stalls.response("1:1:6",1,false).body == "1:2:-1:", "automatic start");
    stalls.response("1:1:2",1,false);
    require(stalls.snapshot()->mode == StallMode::sell, "visible");
    require(stalls.request(1,{.action=7,.id=2},false,true).body.has_value(),"visit");
    stalls.inventory(1,stall(3));
    stalls.response("1:1:7",1,false);
    require(!stalls.snapshot(), "wrong owner ignored");
    stalls.inventory(1,stall(2));
    require(stalls.snapshot()->mode == StallMode::buy,"confirmation and inventory");
    require(!stalls.request(1,{.action=8,.id=3,.price=41,.vendor=2,.kind=5,.amount=4},false).body,
            "stale price");
    Shop shop;
    shop.open(tab());
    require(shop.buy(1,3,2) == "1:3:2:8:-1" && !shop.buy(1,3,0), "known offer");
    require(shop.recover(1,2) == "1:2:3:9999:-1", "recover item");
    shop.recovered("1:1:2");
    require(!shop.recover(1,2), "consume recovery");
    shop.sold(offer(2,5));
    shop.sold(offer(2,6));
    require(shop.recover(1,2) == "1:2:5:9999:-1","duplicate sale");
    const Item row{3,5,-1,0,0,4,0,7};
    require(shop.sell(1,3,row,{1,5,7,4,0,0}) == "1:3" && !shop.sell(1,3,row,{1,5,8,4,0,0}), "sale snapshot");
    const std::string product = "é😄";
    const Value packs{List{Value{Object{{1,Value{product}}}}}};
    shop.catalog({{1,Value{List{Value{tab()}}}},{3,packs}});
    require(shop.take_catalog() && !shop.take_catalog() && shop.pack(product) == "2024:???", "UTF-16 units");
    require(shop.purchase(1,3,2,1,8,9) == "1:3:2:8:9" && !shop.purchase(1,3,2,2,8,9), "catalog grouping");
    require(shop.snapshot()->open && !shop.snapshot(), "snapshot once");
    require(!shop.tab().empty(), "tab kept after the snapshot");
    require(!stalls.announce("1:test",1,true) && stalls.title() == "test", "own name");
    if (argc == 1) return 0;
    for (int action=0; action<=9; ++action) for (bool riding : {false,true}) {
        for (int price : {0,40,10000001}) {
            Stalls sample;
            sample.inventory(1,stall(1));
            sample.response("1:1:2",1,false);
            sample.inventory(1,stall(2));
            sample.response("1:1:7",1,false);
            auto reply = sample.request(1,{action,3,price,2,5,4,"shop"},riding,true);
            std::cout << reply.body.value_or("-") << '\n';
        }
    }
    for (auto text : {"-1:a","-001:"," -1 :0","-1x:a","1:a","-1","-2:x"})
        std::cout << Shop::top_up(text) << '\n';
    for (int id : {2,3,4}) for (int count : {0,2})
        std::cout << shop.buy(1,id,count).value_or("-") << ' ' << shop.recover(1,id).value_or("-") << '\n';
}
