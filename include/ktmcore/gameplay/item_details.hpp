#pragma once
#include <ktmcore/gameplay/crystals.hpp>
#include <ktmcore/gameplay/rating.hpp>
#include <ktmcore/gameplay/skill_text.hpp>

namespace ktmcore::gameplay {
struct DetailProperty {
    std::string name;
    int index{};
    std::array<int,3> values{};
};
struct BookProperties {
    std::array<int,4> low{}, high{}, skills{-1,-1,-1,-1};
    int power{};
};
struct DetailItem {
    ItemSpec spec;
    std::int64_t price{}, make_cost{};
    std::string intro;
    std::vector<std::pair<int,int>> requirements;
    std::vector<DetailProperty> basic, enhancement, rider;
    std::optional<BookProperties> book;
    int nearby = -1, formation = -1, suite{};
};
struct DetailSet {
    std::string name;
    std::array<std::string,10> pieces;
    std::vector<DetailProperty> effects;
};
struct DetailOffer {
    int currency{}, reputation{}, rank{}, honor{};
    std::int64_t guild{}, payment{}, price{};
};
struct DetailContext {
    struct Standing { std::string name; std::map<int,std::string> ranks; };
    struct Rolls { int count{}; std::vector<int> offsets; };
    std::map<int,Faction> factions;
    std::map<int,Standing> reputation;
    std::map<int,int> standing;
    std::vector<double> mantles;
    std::unordered_map<ItemId,std::map<int,Rolls>> generated;
    int level{}, faction = -1, route = -1, sex = -1;
    std::int64_t wealth{}, now{};
    std::function<std::int64_t(std::string_view)> milliseconds;
    std::vector<Learned> learned;
    std::map<int,BagItem> worn;
    std::optional<Stock> owned;
};
struct DetailLine {
    std::string text, tint, rich;
    static DetailLine colored(std::string text, std::string tint = "ffffff");
};
struct ItemCard {
    std::string name, quality, color, icon, price, author;
    bool unmet{};
    int units{};
    std::vector<DetailLine> lines;
};
struct ItemPair {
    ItemCard main;
    std::optional<ItemCard> other{};
};
class ItemDetails {
public:
    const Rating& rating;
    const SymbolText& symbols;
    explicit ItemDetails(const Rating& rates, const SymbolText& text) : rating(rates), symbols(text) {}
    std::unordered_map<ItemId,DetailItem> items;
    std::map<int,DetailSet> sets;
    std::map<int,int> signet_experience;
    const Spells* spells{};
    const SkillText* skill_text{};
    static int scale_roll(const GearRule& base, const GearRule& upgraded, std::size_t field, int roll);
    static std::string lifetime(std::int64_t ms);
    static std::string slot_name(int slot);
    static std::string type_name(int detail);
    static int compare_slot(int detail);
    static std::string currency(int unit);
    static std::string sex_name(int value);
    std::optional<ItemPair> details(const BagItem& row, const DetailContext& context,
                                    const DetailOffer* offer = nullptr) const;
private:
    struct Equipped {
        const DetailContext& context;
        std::map<int,const BagItem*> worn{};
        bool unlock{};
    };
    using Lines = std::vector<DetailLine>;
    Equipped equipment_context(const DetailContext& context) const;
    const BagItem* comparison(const DetailItem& item, const DetailContext& context) const;
    ItemCard card(const BagItem& row, const DetailItem& item, const Equipped& view, const DetailOffer* offer) const;
    std::string price(const BagItem& row, const DetailItem& item, const DetailOffer* offer) const;
    void byline(ItemCard& card, const BagItem& row, const DetailOffer* offer, const DetailContext& context) const;
    void requirements(const DetailItem& item, const DetailContext& context, Lines& lines) const;
    int activation(const DetailItem& item, int series, const Equipped& view, bool rolled, int count, Lines& lines) const;
    void attributes(const DetailItem& item, const BagItem& row, int series, const Equipped& view, Lines& lines) const;
    void enhancement(const DetailItem& item, int forge, int series, Lines& lines) const;
    void suite(const DetailItem& item, const DetailContext& context, Lines& lines) const;
    void signet(const ItemParams& params, int series, Lines& lines) const;
    void book(const BookProperties& stats, const BagItem& row, int tier, const DetailContext& context, Lines& lines) const;
    void special_skills(const DetailItem& item, const DetailContext& context, Lines& lines) const;
};
} // namespace ktmcore::gameplay
