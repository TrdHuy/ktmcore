#include <ktmcore/gameplay/spells.hpp>
#include "../test_support.hpp"
using namespace ktmcore::gameplay;
using namespace ktmcore::gameplay::automation;
namespace {
Column column(int value) {
    Column c{2,1,{}};
    c.values.fill(value);
    return c;
}
}
int main() {
    Spells book;
    auto& def = book.skills[12];
    def.id = 12;
    def.curve = "test";
    def.weapon = 11;
    def.faction = 5;
    def.route = 2;
    def.cost_type = 1;
    def.target = "enemy";
    require(def.needs_target() && def.validate({5,2,{},false}).empty(), "route");
    require(def.usable({5,2,12,true}) && !def.validate({5,2,12,true}).empty(), "picker vs cast");
    auto& curve = book.curves["test"];
    curve[1281][0] = column(33);
    curve[221][0] = column(3);
    curve[221][1] = column(1);
    curve[1793][0] = column(51);
    curve[1793][1] = column(14);
    book.related[3][51][800][0] = column(20);
    book.triggers[12][99] = {100,14,2,5};
    require(book.automatic(12,100)->maximum == 5 && !book.automatic(12,101), "automatic bounds");
    require(book.resources(def,1,{100,32,100}) == "Nội lực không đủ!", "cost");
    require(book.properties(12,0).empty() && book.properties(12,100).at(1281).values[0] == 33, "level bounds");
    std::vector<Learned> rows{{12,2,255},{12,1,0},{12,1,255}};
    for (int i = 0; i < 3; ++i) {
        auto bonus = book.support(rows,5,2).at(51);
        require(bonus.damage == 28 && bonus.props.at(800).values[0] == 40, "immutable support");
    }
    require(book.support(rows,5,1).empty() && book.enchant(3,51,1).at(800).values[0] == 20, "source retained");
    Properties base{{4,{{INT32_MAX,1,2},{2,3,4}}}};
    Spells::merge_values(base,{{4,{{1,2,3},{}}}});
    require(base.at(4).values[0] == INT32_MIN && base.at(4).types[0] == 2, "wrap and retain types");
    require(crystal_allowed(396,12) && !crystal_allowed(195,0), "crystal bands");
    std::vector<int> ids{12,14,12,12,12,12};
    require(applied(ids,book).size() == 5 && selections(ids,rows,book)[1] == -1, "saved slots");
    Products items;
    items[3].name = "three";
    items[1].name = "one";
    items[7].name = "seven";
    std::vector<ktmcore::protocol::Item> goods{{81,1,0,0,0,3,0,0},{83,3,0,0,0,2,0,1}};
    std::vector<MedicineChoice> dir{{3,true,true},{1,true,false}};
    SavedChoices saved{{12},{},7,1};
    auto picks = choices(rows,book,{5,2,{},false},items,dir,goods,&saved);
    require(picks.hp[0].id == 3 && picks.mp.size() == 1 && picks.saved_hp.contains(7), "directory order");
}
