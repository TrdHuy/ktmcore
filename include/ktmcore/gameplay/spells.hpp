#pragma once
#include <ktmcore/gameplay/consumables.hpp>

namespace ktmcore::gameplay {

struct Learned {
    int id{}, level{}, bonus{};
    std::int64_t start{}, cooldown{};
    bool allowed{};
    int effective() const;
};
struct School {
    int faction{}, route{};
    std::optional<int> category;
    bool equipped{};
};
struct Skill {
    int id{}, type{}, faction{}, route{}, weapon{}, cost_type{}, radius{};
    bool aura{}, no_target{};
    std::string target, name, icon, curve;
    int requirement{}, maximum{}, element{};
    std::string short_desc, description;
    bool horse_limit{};
    int start_skill{}, vanish_skill{}, finish_skill{};
    bool usable(const School& school) const;
    bool needs_target() const;
    std::string validate(const School& school) const;
};
std::string weapon_name(int weapon);
const Learned* learned_skill(std::span<const Learned> learned, int id);
bool cooling(std::span<const Learned> learned, int id, std::int64_t now);

struct Modifier {
    std::array<int,3> values{}, types{};
};
struct Column {
    int type{}, first{};
    std::array<int,100> values{};
};
using Curve = std::unordered_map<int,std::array<std::optional<Column>,3>>;
using Properties = std::unordered_map<int,Modifier>;
struct SkillBonus { int damage{}; Properties props; std::vector<int> order; };
using SkillSupport = std::unordered_map<int,SkillBonus>;
struct AutomaticSkill { int percent{}, level{}, delay{}, maximum{}; };

struct Spells {
    std::unordered_map<int,Skill> skills;
    std::unordered_map<std::string,Curve> curves;
    std::unordered_map<int,std::unordered_map<int,Curve>> related;
    std::unordered_map<int,std::array<AutomaticSkill,100>> triggers;
    // XML property order controls the order of tooltip lines.
    std::unordered_map<std::string,std::vector<int>> curve_order;
    std::unordered_map<int,std::vector<int>> related_order;
    std::unordered_map<int,std::unordered_map<int,std::vector<int>>> enchant_order;
    const Skill* skill(int id) const;
    Properties properties(int id, int level) const;
    Properties enchant(int id, int target, int level) const;
    std::optional<AutomaticSkill> automatic(int id, int level) const;
    static Properties at_level(const Curve& effects, int level);
    SkillSupport support(std::span<const Learned> learned, int faction, int route) const;
    // Regular cards and child descriptions apply learned bonuses once. An
    // enchantment preview instead displays the supplied enchantment as-is.
    Properties display_properties(int id, int level, const SkillSupport& support) const;
    static void merge_values(Properties& base, const Properties& extra);
    std::string resources(const Skill& skill, int level,
                          const std::array<std::int64_t,3>& bars) const;
};

struct Pick {
    ItemId id{};
    std::string title, icon;
};
struct SavedChoices {
    std::vector<int> training, duel;
    ItemId hp{}, mp{};
};
struct Picker {
    std::vector<Pick> skills, hp, mp;
    std::unordered_map<ItemId,Pick> saved_skills, saved_hp, saved_mp;
};
struct MedicineChoice {
    ItemId id{};
    bool hp{}, mp{};
};

namespace automation {
int crystal_level(ItemId id);
bool crystal_allowed(ItemId id, int minimum);
std::vector<int> selections(std::span<const int> ids, std::span<const Learned> learned,
                            const Spells& book);
std::vector<int> applied(std::span<const int> ids, const Spells& book);
Picker choices(std::span<const Learned> learned, const Spells& book, const School& school,
               const Products& items, std::span<const MedicineChoice> directory,
               Goods goods, const SavedChoices* saved = nullptr);
} // namespace automation
} // namespace ktmcore::gameplay
