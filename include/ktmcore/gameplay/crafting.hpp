#pragma once
#include <ktmcore/gameplay/bag.hpp>

namespace ktmcore::gameplay {
int recommended_element(int detail, int series);
std::string element_name(int element);
std::string element_hue(int element);
struct Recipe {
    struct Product { ItemId item; int rate; };
    struct Material { ItemId item; int count; };
    int id{}, category{}, kind{}, level{}, cost{}, gain{}, frames{};
    std::vector<Product> products;
    std::vector<Material> materials;
};
struct CraftCard {
    BagItem source;
    std::string name, element, hue = "ffffff";
    bool unbound{};
    int rate{}, recipe{};
};
struct CraftChoices {
    using Labels = std::vector<std::pair<int,std::string>>;
    int gene{};
    Labels categories, kinds, levels, recipes;
    std::vector<CraftCard> cards;
    bool can_choose_kind{}, can_choose_level{};
};
struct CraftStatus {
    std::string summary, text;
    int percent{}, experience{}, threshold{}, cost{}, gain{};
    bool selected{}, sufficient{}, pending{}, ready{}, automatic{};
};
struct Crafting {
    struct Group { int gene, category; std::string name; };
    struct Part { BagRecord item; int series{}, detail{}; };
    struct Trade { int level = -1, experience = -1; };
    struct Components { std::vector<CraftCard> products, materials; };
    struct Request { std::optional<int> id{}; std::string warning{}; };
    using Trades = std::map<int,Trade>;
    using Energy = std::array<int,2>;
    std::vector<Group> categories;
    std::vector<Recipe> recipes;
    CraftChoices::Labels descriptions;
    std::map<int,int> thresholds;
    std::unordered_map<ItemId,Part> items;
    Trades skills;
    Energy energy{};
    Stock goods;
    int gene = 1, category = -1, kind = -1, level = -1, displayed_skill = -1, percent{};
    std::optional<Recipe> recipe;
    bool ready{}, selected{}, sufficient{}, pending{}, automatic{};
    double duration = -1, elapsed{};
    void reset(int tab);
    void choose(int group, int type = -1, int rank = -1);
    int rank() const;
    std::optional<CraftCard> preview(ItemId id, int count = 1) const;
    Components components() const;
    CraftChoices choices() const;
    void select(int id);
    std::int64_t quantity(ItemId id) const;
    Request request();
    void begin();
    void advance(double delta);
    void finish();
    std::string details() const;
    void observe(Energy points, Stock inventory, Trades learned, std::span<const int> events);
    CraftStatus status() const;
};
} // namespace ktmcore::gameplay
