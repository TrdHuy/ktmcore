#include <ktmcore/gameplay/skill_tree.hpp>
#include "../test_support.hpp"

using namespace ktmcore::gameplay;
namespace {
Column pair(int first, int second, int type = 0) {
    Column column{type,1,{}};
    column.values[0] = first;
    column.values[1] = second;
    return column;
}

// Regression for the shared support entry in the original tooltip. The first
// contribution must not acquire the second one's value when switching levels.
Spells sample_book() {
    Spells book;
    for (int id : {64,828,1203,1291}) {
        auto& skill = book.skills[id];
        skill.id = id;
        skill.maximum = 10;
        skill.curve = std::to_string(id);
    }
    book.skills[1203].faction = 3;
    book.skills[1203].route = 1;
    book.curves["64"][1286][0] = pair(120,151);
    for (int id : {828,1203,1291}) {
        auto& link = book.curves[std::to_string(id)][221];
        int enchant = id == 1203 ? 1 : 28;
        link[0] = pair(enchant,enchant);
        link[1] = pair(1,2);
    }
    book.related[28][64][1286][0] = pair(50,50,1);
    book.related[1][64][1286][0] = pair(20,23,2);
    return book;
}

void check_card(const Spells& book, const std::vector<Learned>& learned,
                int faction, int route, int current, int next) {
    Faction school{"",0,{{1,"",{64}}}};
    SkillTree tree;
    tree.load_rows(&school,route,120,3,learned,book,1,0);
    tree.choose(1);
    tree.adjust(0,1);
    for (int open = 0; open < 3; ++open) {
        auto card = tree.details(0,book,{},faction);
        require(card && card->id == 64, "skill card");
        std::vector<int> values;
        for (const auto& line : card->lines) {
            if (!line.level) continue;
            const auto& modifier = line.properties.at(1286);
            require(modifier.types[0] == 0, "keep base property type");
            values.push_back(modifier.values[0]);
        }
        require(values == std::vector<int>{current,next}, "current and next across repeated opens");
        require(book.properties(64,1).at(1286).values[0] == 120 &&
                book.properties(64,2).at(1286).values[0] == 151, "base levels immutable");
        require(book.enchant(28,64,1).at(1286).values[0] == 50 &&
                book.enchant(1,64,1).at(1286).values[0] == 20, "enchantment previews immutable");
    }
}
}

int main() {
    const auto book = sample_book();
    Learned target{64,1,0,0,0,true};
    check_card(book,{target},3,1,120,151);
    check_card(book,{target,{828,1}},3,1,170,201);
    check_card(book,{target,{1203,1}},3,1,140,171);
    check_card(book,{target,{828,1},{1203,1}},3,1,190,221);
    check_card(book,{target,{1203,1},{828,1}},3,1,190,221);
    check_card(book,{target,{828,1},{1203,0,1}},3,1,170,201);
    check_card(book,{target,{828,1},{1203,1}},3,2,170,201);
    check_card(book,{target,{828,1},{1203,1}},4,1,170,201);
    check_card(book,{target,{828,1},{1203,1,1}},3,1,193,224);
    check_card(book,{target,{828,1},{1291,1}},3,1,220,251);
    check_card(book,{target},3,1,120,151);
}
