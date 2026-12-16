#include <ktmcore/gameplay/crafting.hpp>
#include "../test_support.hpp"
using namespace ktmcore::gameplay;
int main() {
    Crafting c;
    c.recipes = {{4,1,2,3,100,12,36,{{1,100}},{{2,4}}},
                 {7,1,2,4,50,10,0,{{1,100}},{}},
                 {9,1,2,3,50,10,0,{{9,100}},{} }};
    c.descriptions = {{2,"armor"}};
    c.categories = {{1,1,"old"},{1,1,"new"},{0,2,"other"}};
    c.items = {{1,{{"hat","",true},2,3}},{2,{{"cloth","",false}}}};
    c.energy = {20,100};
    c.skills[1] = {3,40};
    c.thresholds[4] = 50;
    c.choose(1,2,3);
    auto choices = c.choices();
    require(choices.can_choose_kind && choices.can_choose_level && choices.cards.size() == 1 &&
            choices.categories[0].second == "new" && choices.cards[0].element == "Hệ Hỏa","filter and order");
    c.select(7);
    require(!c.request().warning.empty(),"inaccessible level");
    c.select(4);
    c.automatic = true;
    require(c.request().warning == "Số lượng cloth không đủ!" && !c.automatic,"missing materials");
    BagItem a;
    a.item.id = 2;
    a.item.count = 2;
    c.goods = {a,a};
    require(c.request().id == 4 && !c.request().id && c.pending,"send once per pending recipe");
    c.select(4);
    require(!c.ready && c.components().materials[0].source.item.count == 4,"selection during crafting");
    c.observe(c.energy,c.goods,c.skills,std::array{50058});
    c.advance(1);
    require(c.status().percent == 50 && c.status().threshold == 50,"progress and experience");
    c.reset(0);
    c.advance(1);
    c.observe(c.energy,c.goods,c.skills,std::array{50059});
    require(c.ready && !c.pending && !c.selected && c.percent == 100 && c.status().experience == 40,
            "prior progress and displayed skill survive category change");
}
