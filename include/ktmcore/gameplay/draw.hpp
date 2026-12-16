#pragma once
#include <ktmcore/gameplay/calendar.hpp>

namespace ktmcore::gameplay {
struct Blessing {
    struct Grant { ItemId id; int amount; };
    struct Record {
        std::string result, word, thing;
        std::vector<Grant> buffs, items;
    };
    struct Award { BagItem source; std::string name, icon; };
    std::string history, word, thing, buffs;
    std::vector<Award> awards;
    static Blessing describe(std::string_view key, std::span<const Record> prayers,
                             const std::map<ItemId,std::string>& skills, const Calendar::Catalog& items,
                             const std::string& fallback);
};
struct Prayer {
    int start{}, target{}, selected = -1;
    std::int64_t total{};
    double walked{}, speed{}, life{};
    bool snap{}, rolling{};
    static int position(int angle);
    static int destination(int slot, int offset);
    void apply(int action, std::string_view key, int stop, int rounds, int offset);
    void step(double delta);
    double angle() const;
};
struct DrawPrize { ItemId id; int quantity, effect; };
struct DrawCell {
    std::optional<BagItem> source;
    std::string name;
    int quantity{}, effect{};
};
struct PrizeDraw {
    static constexpr int size = 28;
    std::vector<DrawCell> rows, history;
    int stop = -1, index = -1;
    std::int64_t remaining{};
    bool begin{}, claim{}, choices = true;
    double pause{}, elapsed{};
    std::string warning;
    struct Intent { int action, method; };
    static DrawCell named(const DrawPrize& data, const Calendar::Catalog& items);
    bool receive(std::span<const DrawPrize> data, int pos, std::span<const int> fields,
                 const Calendar::Catalog& items, int rounds);
    std::optional<Intent> request(int action, int method);
    bool step(double delta);
    bool running() const { return remaining > 0; }
};
} // namespace ktmcore::gameplay
