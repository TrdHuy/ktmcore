#pragma once
#include <ktmcore/gameplay/skill_tree.hpp>
#include <set>

namespace ktmcore::gameplay {
struct TextRule { int symbol{}; std::vector<std::string> arguments; };
struct SymbolText {
    std::unordered_map<int,std::string> names, descriptions, states;
    std::unordered_map<std::string,int> ids;
    std::unordered_map<int,TextRule> rules;
    std::string argument(std::string_view op, const std::array<int,3>& values) const;
    std::string format(std::string_view name, const std::vector<std::string>& args) const;
    std::string describe(int key, const std::array<int,3>& values) const;
};
struct Trigger {
    int cast{}, lost_buff = -1, hp_below = -1, total_crit{};
    bool when_hit{}, hit_target{}, crit{}, after_die{};
    std::vector<int> hit_by, hit_with;
    std::array<int,3> timers{-1,-1,-1};
};
using Description = std::vector<SkillLine>;
class SkillText {
public:
    explicit SkillText(const Spells& book, const SymbolText& symbols) : book_(book), symbols_(symbols) {}
    std::unordered_map<int,Trigger> triggers;
    Description expand(const SkillCard& card) const;
    Description describe(int id, int level, const SkillSupport& support) const;
    std::string trigger(const Trigger& condition) const;

private:
    struct Chain {
        std::set<std::pair<int,int>> links;
        std::set<int> automatic;
    };
    const Spells& book_;
    const SymbolText& symbols_;
    void append(Description& out, const Skill& skill, const Properties& props,
                const std::vector<int>& order, int level, const SkillSupport& support,
                bool child, bool preview, Chain chain) const;
    void automatic(Description& out, int id, int level, const SkillSupport& support, Chain chain) const;
    const std::vector<int>& order(const Skill& skill) const;
};
} // namespace ktmcore::gameplay
