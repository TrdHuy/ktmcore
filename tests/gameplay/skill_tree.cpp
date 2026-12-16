#include <ktmcore/gameplay/skill_tree.hpp>
#include "../test_support.hpp"
using namespace ktmcore::gameplay;
int main() {
    Spells book;
    for (int id : {1,2,10,20}) {
        auto& s = book.skills[id];
        s.id = id;
        s.requirement = id;
        s.maximum = 5;
        s.name = std::to_string(id);
    }
    auto& skill = book.skills[20];
    skill.faction = 4;
    skill.route = 7;
    skill.radius = 520;
    std::vector<Learned> rows{{1},{2},{20,1,2,0,0,true},{10,0,0,0,0,true}};
    Faction school{"A",1,{{7,"B",{20,10}},{8,"C",{10}}}};
    SkillTree tree;
    tree.load_rows(&school,7,21,4,rows,book,2,50);
    require(tree.groups.size() == 3 && tree.view().front().row.id == 2, "common basic");
    require(!tree.needs_refresh(50,7,4) && tree.needs_refresh(51,7,4), "replacement");
    tree.choose(1);
    require(tree.view().front().display == "Chưa học", "first by requirement");
    tree.adjust(0,1);
    tree.adjust(0,-1);
    require(!tree.order() && tree.view().front().display == "0", "undo to zero");
    tree.adjust(1,1);
    tree.adjust(1,1);
    require(tree.remaining == 3 && tree.order()->changes.front().second == 1, "role cap");
    auto details = tree.details(1,book,{{4,school}},4);
    require(details && details->lines.back().level == 4 &&
            details->lines[details->lines.size()-2].text == "Cự ly thi triển: <color=#ffff1a>520</color>",
            "saved bonus and next-level range");
    tree.choose(2);
    tree.adjust(0,1);
    require(!tree.order() && tree.remaining == 4, "branch reset");
}
