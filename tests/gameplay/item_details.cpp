#include <ktmcore/gameplay/item_details.hpp>
#include "../test_support.hpp"
#include <algorithm>
using namespace ktmcore::gameplay;
namespace {
bool has(const ItemCard& card, std::string_view label, std::string_view tint = {}) {
    return std::any_of(card.lines.begin(),card.lines.end(),[&](auto& line){
        return line.text == label && (tint.empty() || line.tint == tint);
    });
}
}
int main() {
    Rating rating;
    SymbolText symbols;
    ItemDetails details(rating,symbols);
    auto& item = details.items[4];
    item.spec.record = {"armor","icon",true};
    item.spec.detail = 3;
    item.spec.level = 7;
    item.price = 101;
    item.make_cost = 9000;
    item.spec.hidden = {{"hidden",1,0}};
    item.suite = 3;
    details.sets[3].name = "set";
    rating.modifiers[{"hidden",1}] = {"",0,{10,0,0},{20,0,0}};
    rating.modifiers[{"hidden",2}] = {"",0,{30,0,0},{50,0,0}};
    symbols.ids["hidden"] = 1;
    symbols.descriptions[1] = "<color=yellow>Plus {0}</color>";
    BagItem row;
    row.item = {50,4,-1,1,0,1,0,5};
    row.series = 3;
    row.strong = 71;
    row.bag_name = "generated";
    DetailContext context;
    context.generated[50][7] = {1,{5,0,0}};
    BagItem other = row;
    other.item.slot = 1;
    auto unknown = other;
    unknown.item.id = 9000;
    context.owned = Stock{unknown,other};
    auto pair = details.details(row,context);
    require(pair && !pair->other && pair->main.price == "Giá bán: 50 Bạc" &&
            has(pair->main,"Plus +40 (30 - 50)","c2c2c2"),"first unknown gear blocks comparison");
    symbols.ids["timer"] = 2;
    symbols.descriptions[2] = "Delay {1}";
    item.enhancement = {{"timer",1,{0,18,0}},{"timer",1,{0,-1,0}},{"timer",1,{0,2147483647,0}}};
    auto timers = details.details(row,context);
    require(timers && has(timers->main,"(+1) Delay 1") && has(timers->main,"(+1) Delay -0") &&
            has(timers->main,"(+1) Delay 119304650"),"equipment duration labels match skill descriptions");
    item.enhancement.clear();
    context.owned->erase(context.owned->begin());
    auto& unlock = context.owned->emplace_back();
    unlock.item = {70,5,101,0,0,1,0,0};
    details.items[5].enhancement = {{"active_all_ornament",99,{}}};
    pair = details.details(row,context);
    require(pair->other && has(pair->main,"Plus +40 (30 - 50)","2df600") &&
            has(pair->main,"set(1/3)"),"reserve unlock but not set count");
    require(!details.details(other,context)->other,"same equipped record suppresses comparison");
    row.item.forge = 0;
    row.params[3] = "owner";
    DetailOffer offer;
    offer.honor = 1;
    offer.guild = 5;
    auto card = details.details(row,context,&offer)->main;
    require(card.author == "owner" && !card.unmet && card.price == "Giá mua: 5 Bang cống" &&
            has(card,"Phân giải thu được 9 Ngũ Hành Hồn Thạch"),"authorship and signed refinement");
    auto label = DetailLine::colored("<b>label</b><br><color=#ff3300>text<color>");
    require(label.text == "label\ntext" && label.rich == "label\n<color=#ff3300>text</color>","rich text filter");
    item.spec.detail = 14;
    item.book.emplace();
    item.book->power = 5;
    item.book->skills[0] = 8;
    row.params[0] = "3";
    row.params[1] = "<b>user</b>";
    context.generated[50][3] = {1,{1,2,3,4}};
    Spells spells;
    auto& skill = spells.skills[8];
    skill.id = 8;
    skill.name = "magic";
    SkillText text(spells,symbols);
    details.spells = &spells;
    details.skill_text = &text;
    card = details.details(row,context)->main;
    require(has(card,"Sức: +16") && has(card,"Luyện: <b>user</b>/") &&
            has(card,"[Cấp 1]") && has(card,"[Cấp 10]"),"rolled book and literal player text");
    item.spec.detail = 15;
    item.nearby = 8;
    card = details.details(row,context)->main;
    require(has(card,"Hiệu quả toàn bản đồ") && has(card,"Cấp 5 [Cấp cao nhất]"),"formation skill levels");
}
