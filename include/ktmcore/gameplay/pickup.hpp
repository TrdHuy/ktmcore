#pragma once
#include <ktmcore/gameplay/bag.hpp>
#include <ktmcore/gameplay/combat_state.hpp>

namespace ktmcore::gameplay {
struct Drop {
    std::int64_t id{};
    ItemId item{};
    Position point{};
    int stars{};
};
struct PickupRules {
    bool enabled{};
    int radius{};
    bool crystals{};
    int minimum_level{};
    bool equipment{};
    int minimum_stars{};
    bool other{};
};

struct Pickup {
    static constexpr int scan_ms = interval_ms::drop;
    static constexpr int pause_ms = interval_ms::loop*2;
    std::int64_t check_at{}, reset_at{};
    std::unordered_set<std::int64_t> attempted;
    void refresh(std::int64_t now);
    static bool accepts(const Drop& row, const BagCatalog& items, const PickupRules& options);
    static bool full(Goods goods);
    std::int64_t choose(std::int64_t now, Position hero, std::span<const Drop> drops,
                        const BagCatalog& items, Goods goods, const PickupRules& options,
                        bool fighting, bool idle);
};

namespace equipment {
inline constexpr std::array feeds{0,3,4,2,5,1}, defeats{0,2,5,4,1,3},
                            fed_by{0,5,3,1,2,4}, defeated_by{0,4,1,5,3,2};
bool fits(std::span<const int> series, int source, int target);
int slot(int detail);
std::optional<std::array<int,2>> activation(int index);
std::string label(ItemId id, std::string_view name, std::int64_t value);
int tier(int units);
} // namespace equipment
} // namespace ktmcore::gameplay
