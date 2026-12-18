#pragma once
#include <ktmcore/gameplay/bag.hpp>

namespace ktmcore::gameplay {
struct RoleVisuals {
    struct School { std::string name; int element{}; };
    struct Art { int category = -1, male = -1, female = -1; };
    std::map<std::int64_t,std::string> portraits, elements;
    std::map<std::int64_t,School> schools;
    std::map<ItemId,Art> items;
    std::map<std::string,std::map<int,std::string>> parts;
    bool glow{};
};
using Outfit = std::map<int,BagItem>;
struct ProfileState {
    std::int64_t id{}, level{}, faction{}, world{}, prestige{}, wealth{};
    std::string name;
    bool reserve{};
    Outfit gear;
    static ProfileState snapshot(ProfileState role, BagRows goods, bool reserve);
};
struct Inspection {
    bool full{}, male{};
    std::int64_t id{}, level{};
    std::string name, school, guild, family, portrait, element, color = "ffffff";
    Outfit gear;
    std::map<std::string,std::string> skin;
    struct Glow { int category; std::int64_t series, level; };
    std::optional<Glow> glow;
    struct Action {
        enum Kind { unequip, share } action;
        std::string label;
        protocol::ItemCheck item;
    };
    struct Cell { BagItem source; std::vector<Action> actions{}; };
    std::map<int,Cell> slots;

    static std::optional<Inspection> build(int code, const serialization::Object& row, const RoleVisuals& visuals);
    static std::optional<Inspection> profile(const ProfileState& state, const RoleVisuals& visuals, int sex);
    void prepare(const BagCatalog& items, bool own);
    // GPU resources stay in the client. The core only schedules renderable layers.
    struct Layer { int side; bool drawable; };
    using Pose = std::vector<Layer>;
    using Readiness = std::map<std::size_t,double>;
    static std::vector<Readiness> preview(std::span<const Pose> poses, int category, double star_alpha);
};
} // namespace ktmcore::gameplay
