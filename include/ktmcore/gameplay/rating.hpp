#pragma once
#include <ktmcore/gameplay/pickup.hpp>

namespace ktmcore::gameplay {
struct MagicProperty { std::string name; int level{}, index{}; };
struct GearRule {
    std::string suffix;
    double value{};
    std::array<int,3> minimum{}, maximum{};
};
struct ItemSpec {
    BagRecord record;
    int detail{}, level{}, bind_type{};
    double value{};
    std::vector<MagicProperty> green, hidden;
};
using ItemSpecs = std::unordered_map<ItemId,ItemSpec>;
struct StarScore {
    std::string name_color;
    int units{}, empty{}, filled{};
    double value{};
};
struct StarThreshold {
    int detail{}, units{};
    std::map<int,double> minimum;
};
struct Rating {
    // Except for ordered thresholds, duplicate XML keys retain the first entry.
    std::map<std::pair<std::string,int>,GearRule> modifiers;
    std::map<std::string,int> sources;
    std::map<std::string,std::vector<double>> destinations;
    std::map<int,double> positions, types, levels, enhancements, signet_levels;
    std::map<int,StarScore> stars;
    std::vector<StarThreshold> thresholds;
    const GearRule* modifier(const MagicProperty& prop) const;
    std::string suffix(std::span<const MagicProperty> rows) const;
    std::string label(const ItemSpec& item, std::int64_t forge, bool enhance = true) const;
    double adjusted(const ItemSpec& item, std::int64_t forge) const;
    std::optional<StarScore> calculate(const ItemSpec& item, std::int64_t forge, const ItemParams& params) const;
    static std::string wealth_text(std::int64_t points);
    static std::string score_color(const std::optional<StarScore>& score);
    std::string color(const ItemSpec& item, std::int64_t forge, const ItemParams& params) const;
};

struct StallEntry {
    ItemId id{};
    BagItem source{};
    std::int64_t price{};
    std::string icon{}, name{}, color{};
    int tier{};
    bool allowed{};
};
using StallEntries = std::vector<StallEntry>;
struct StallItems {
    static StallEntries listings(std::span<StallEntry> rows, const std::map<ItemId,std::int64_t>& prices);
    static StallEntries decorate(std::span<const StallEntry> rows, const ItemSpecs& items, const Rating& rating);
};
} // namespace ktmcore::gameplay
