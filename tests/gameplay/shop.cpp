#include <ktmcore/gameplay/shop.hpp>
#include "../test_support.hpp"
using namespace ktmcore::gameplay;
int main() {
    Shop shop;
    shop.local_ms = 100;
    shop.items[3].price = 101;
    shop.items[3].item.record.name = "item";
    shop.items[4].particular = 1551;
    shop.items[4].coupon_value = 50;
    BagItem row;
    row.item = {9,4,-1,0,0,15,1,2};
    ShopTab tab;
    tab.currency = 2;
    tab.rows = {{7,3,0,1,1,1,2,0,101,1},{8,9}};
    tab.returns = {row};
    tab.expires_ms = 1000;
    std::array<std::int64_t,4> funds{0,0,505,0};
    auto state = shop.view(tab,true,funds);
    require(state.offers.size() == 1 && state.offers[0].maximum == 5 && state.offers[0].duration_ms == 900 &&
            tab.rows[0].limit == 2 && state.offers[0].listing.limit == 3,"timed shop leaves original row intact");
    auto counter = shop.counter(7,{},true,&tab,true);
    require(counter.cards.at(7).expires == "1970-01-01 00:01:00" &&
            counter.buyback.front().cost == "1 bạc khóa","buyback price is per item regardless of quantity");
    Shop::Groups groups;
    groups[0].push_back(tab);
    auto catalog = shop.catalog(groups,{},funds,tab.returns);
    auto& offers = catalog.groups[0][0].offers;
    require(offers.size() == 2 && offers[0].maximum == 1 && offers[0].unbound && !offers[1].exists &&
            offers[0].prices.at(9) == 50 && Shop::cost(101,3,50) == 150,"coupon rounds before multiplying");
    funds[2] = 60;
    catalog.balance(funds);
    require(offers[0].maximum == 0,"undiscounted affordability");
    shop.replace_coupons(catalog,{});
    require(offers[0].prices.size() == 1,"expired coupon removed");
    auto stall = shop.stall(StallDisplay::sell,42,"","name",tab.returns,{{9,45}},tab.returns);
    require(stall.title == "name" && stall.listed.front().price == 45,"stall title and explicit price");
    Navigation terrain;
    terrain.walkable = [](Position p){ return p.x == 100; };
    require(Shop::approach({50,0},{100,0},terrain).open &&
            Shop::approach({0,0},{100,0},terrain).walk == Position{100,0},"seller fallback");
}
