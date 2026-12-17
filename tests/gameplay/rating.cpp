#include <ktmcore/gameplay/rating.hpp>
#include "../test_support.hpp"
using namespace ktmcore::gameplay;
int main(){
    Rating r;
    r.modifiers[{"a",1}] = {"A",200};
    r.modifiers[{"b",2}] = {"B",150};
    r.positions = {{1,100},{2,200}};
    r.sources["a"] = 0;
    r.destinations["b"] = {400};
    r.types[4] = 100;
    r.levels[3] = 100;
    r.enhancements = {{0,5},{1,10},{2,20}};
    ItemSpec item{{"Base","icon",true},4,3,0,100,{{"a",1,5}},{{"b",2,4}}};
    require(r.adjusted(item,1) == 617,"include green and hidden pair before applying enhancements");
    require(r.label(item,1) == "Base - B +1","hidden suffix has priority");
    require(!r.calculate(item,1,{}),"missing star table");
    r.stars[6] = {"purple",6};
    r.stars[2] = {"green",2};
    r.thresholds = {{4,2,{{3,0}}},{4,6,{{3,617}}},{16,2,{{3,0}}}};
    require(r.color(item,1,{}) == "d82efa" && r.color(item,0,{}) == "78ff1f","inclusive threshold");
    StallEntries rows{{7},{8},{9},{7}};
    rows.back().source.item.id = 5;
    rows.back().source.item.forge = 1;
    auto listed = StallItems::listings(rows,{{7,15},{9,1}});
    require(listed.size() == 2 && listed[0].source.item.id == 5 && rows[0].price == 15,
            "last update wins at the original position");
    auto decorated = StallItems::decorate(listed,{{5,item}},r);
    require(decorated.size() == 1 && decorated[0].icon == "icon" && decorated[0].color == "d82efa" &&
            decorated[0].name == "Base - B +1","rating and missing definitions");
    r.signet_levels = {{0,50},{1,30}};
    item.detail = 16;
    require(r.calculate(item,1,{{0,"1|2"},{1,"2|3|4"}})->value == 180 &&
            r.calculate(item,1,{{0,"1|x"},{1,"2|3"}})->value == 100,"stop reading on malformed pair");
    // int.Parse accepts surrounding ASCII white space but nothing else.
    require(r.calculate(item,1,{{0," 1 |\t2 "},{1,"\v2\r|\n3\f"}})->value == 180 &&
            r.calculate(item,1,{{0,"1\u00a0|2"}})->value == 100,"numeric white space");
    require(r.stars[2].value == 0 && Rating::wealth_text(2) == "0.0002","do not mutate shared tier");
}
