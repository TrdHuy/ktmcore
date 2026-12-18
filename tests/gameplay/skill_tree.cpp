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

    // C# List.Sort comparator uses only RequireLevel. In the three-row
    // comparison network two tied rows can change relative order.
    Faction common;
    for (int id = 1; id <= 24; ++id) {
        book.skills[id].id = id;
        book.skills[id].requirement = 7;
    }
    book.skills[12].requirement = 1;
    tree.load_rows(&common,0,20,1,std::array{Learned{10},Learned{11},Learned{12}},book,1,51);
    auto& trio = tree.groups.front().rows;
    require(trio[0].id == 12 && trio[1].id == 11 && trio[2].id == 10,"three-row List.Sort tie");
    book.skills[12].requirement = 7;
    rows.clear();
    for (int id = 8; id <= 24; ++id) rows.push_back(Learned{id});
    tree.load_rows(&common,0,20,1,rows,book,8,52);
    std::vector<int> order;
    for (auto& row : tree.groups.front().rows) order.push_back(row.id);
    require(order == std::vector<int>{8,22,21,20,19,18,17,23,16,14,13,12,11,10,15,24},
            "filter basic attack after partitioning the full group");
}
