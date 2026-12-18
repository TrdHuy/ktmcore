#include <ktmcore/gameplay/pickup.hpp>
#include "../test_support.hpp"
using namespace ktmcore::gameplay;
int main() {
    Pickup p;
    BagCatalog items{{1,{"a","b",true}}};
    PickupRules rules{true,100,true,4,true,3,false};
    std::array drops{Drop{1,1,{20,0},3},Drop{2,186,{100,0},0},Drop{3,185,{0,0},0}};
    require(p.choose(0,{},drops,items,{},rules,false,true) == -1, "combat only");
    require(p.choose(0,{},drops,items,{},rules,true,true) == 2, "strict stars and inclusive crystal level");
    require(p.choose(499,{},drops,items,{},rules,true,true) == -1, "scan throttle");
    require(p.choose(500,{},drops,items,{},rules,true,true) == 2, "retry");
    std::vector<ktmcore::protocol::Item> goods(100);
    for (auto& row : goods) row.slot = -1;
    require(p.choose(60000,{},drops,items,goods,rules,true,true) == -1 && p.attempted.empty(), "full");
    using namespace equipment;
    require(slot(1) == slot(2) && slot(19) == -1, "shared weapon position");
    require(activation(0) == std::array{1,8} && !activation(13), "activation");
    require(fits(feeds,3,2) && fits(defeated_by,2,1), "series");
    require(tier(12) == 0 && tier(13) == 1 && tier(19) == 4, "half-star bands");
}
