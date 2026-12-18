#pragma once
#include <ktmcore/gameplay/spells.hpp>
#include <unordered_set>

namespace ktmcore::gameplay {

struct Branch {
    int id{};
    std::string name;
    std::vector<int> skills;
};
struct Faction {
    std::string name;
    int element{};
    std::vector<Branch> branches;
};
struct TreeRow {
    int id{}, requirement{}, level{}, bonus{}, maximum{};
    bool allowed{};
    std::string name, icon, summary;
};
struct TreeGroup {
    int id{};
    std::string name;
    std::vector<TreeRow> rows;
};
struct TreeButton {
    TreeRow row;
    int total{};
    std::string display;
    bool learned{}, less{}, buttons{}, more{};
};
struct Allocation {
    int route{};
    std::vector<std::pair<int,int>> changes;
};

// A property section is expanded by the same formatter as inventory details.
// The level and properties always reflect the saved allocation.
struct SkillLine {
    std::string text;
    std::string tint = "ffffff";
    std::optional<int> level{};
    // Already resolved for this level. Do not merge card.support a second time.
    Properties properties{};
};
struct SkillCard {
    int id{};
    std::string name, icon, summary;
    std::vector<SkillLine> lines;
    // Retain the context for child descriptions, never for re-merging parent rows.
    SkillSupport support;
};

class SkillTree {
public:
    std::vector<TreeGroup> groups;
    std::size_t selected{};
    int route{}, points{}, remaining{};
    bool needs_refresh(std::uint64_t generation, int branch, int available) const;
    void load_rows(const Faction* faction, int branch, int level, int available,
                   std::span<const Learned> learned, const Spells& book, int basic,
                   std::uint64_t generation);
    void choose(std::size_t index);
    bool editable(const TreeRow& row) const;
    void adjust(std::size_t index, int delta);
    std::optional<Allocation> order() const;
    std::vector<TreeButton> view() const;
    std::optional<SkillCard> details(std::size_t index, const Spells& book,
                                     const std::unordered_map<int,Faction>& factions, int faction) const;
private:
    std::uint64_t generation_{};
    std::vector<Learned> source_;
    std::unordered_set<int> edited_;
    std::vector<std::pair<int,int>> added_;
};
} // namespace ktmcore::gameplay
