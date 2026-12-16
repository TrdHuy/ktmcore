#include <ktmcore/gameplay/skill_text.hpp>
#include "../test_support.hpp"
using namespace ktmcore::gameplay;

int main() {
    Spells book;
    SymbolText symbols;
    SkillText view(book,symbols);
    auto& target = book.skills[64];
    target.id = 64;
    target.name = "A";
    target.curve = "miyingzong";
    auto& source = book.skills[828];
    source.id = 828;
    source.curve = "B";
    symbols.names[1286] = "skill_param1_v";
    symbols.names[221] = "addenchant";
    auto constant = [](int n) {
        Column c{0,1,{}};
        c.values.fill(n);
        return c;
    };
    book.curves[target.curve][1286][0] = constant(120);
    book.curves[target.curve][1286][0]->values[1] = 151;
    book.curves[source.curve][221][0] = constant(28);
    book.curves[source.curve][221][1] = constant(1);
    book.related[28][64][1286][0] = constant(50);
    SkillSupport support;
    support[64].props[1286].values[0] = 70;
    SkillCard card{};
    card.id = 64;
    card.support = support;
    for (int level : {1,2})
        card.lines.push_back({"","ffffff",level,book.display_properties(64,level,support)});
    for (int attempt = 0; attempt < 3; ++attempt) {
        auto rows = view.expand(card);
        require(rows.size() == 2 && rows[0].text == "Cự ly di chuyển tối đa: <color=#ffff1a>190</color>"
                && rows[1].text == "Cự ly di chuyển tối đa: <color=#ffff1a>221</color>",
                "current and next already include all learned supports");
        rows = view.describe(828,1,support);
        require(rows.size() == 2 && rows[0].tint == "f868f1"
                && rows[1].text == "Cự ly di chuyển tối đa: <color=#ffff1a>50</color>",
                "raw enchant preview never inherits target bonus");
    }
    symbols.rules[1407] = {1407,{"0"}};
    symbols.descriptions[1407] = "{0} {1}";
    book.curves[target.curve][1407][0] = constant(7);
    require(view.describe(64,1,{}).size() == 1,"unresolved placeholder omitted");
    symbols.ids["addedwith_enemycount"] = 5;
    symbols.names[5] = "addedwith_enemycount";
    symbols.descriptions[5] = "{0}/{1}";
    book.curves[target.curve][5][0] = constant(64);
    book.curve_order[target.curve] = {1286,5};
    auto recursive = view.describe(64,1,support);
    require(recursive.size() == 4 && recursive[0].text == recursive[2].text && recursive[1].text == "0/0",
            "recursive property reference terminates and preserves the parent bonus");
}
