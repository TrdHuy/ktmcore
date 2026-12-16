#pragma once
#include <ktmcore/gameplay/bag.hpp>
#include <ktmcore/gameplay/combat_state.hpp>

namespace ktmcore::gameplay {
// The client decorates these source rows with icons and localized tooltips.
struct ItemGrid {
    using Slots = std::map<std::int64_t,BagItem>;
    int capacity{};
    std::size_t used{};
    bool actions = true;
    Slots slots{};
    static ItemGrid inventory(int capacity, BagRows entries, const Slots& indexed, const BagCatalog& items);
};
struct WarehouseState {
    std::int64_t owner{}, money{}, silver{};
    bool open{}, changed{}, alive{};
    BagRows rows{};
    std::span<const bool> reload_events{};
};
struct Warehouse {
    static constexpr int capacity = 100;
    std::int64_t owner{}, money{}, silver{};
    bool open{}, can_move{};
    std::string hand_label, store_label;
    std::optional<bool> reload{};
    ItemGrid bag, store;
    static Warehouse screen(const WarehouseState& state, const Conditions& conditions,
                            const ItemGrid& bag, const BagCatalog& items);
};
struct ExchangeState {
    using Rows = std::vector<std::optional<BagItem>>;
    bool open{};
    std::int64_t offer{}, receive{};
    Rows mine, theirs;
};
struct Exchange {
    static constexpr int capacity = 10;
    bool full{};
    std::int64_t available{}, tax{};
    std::array<std::string,3> labels;
    ItemGrid bag, mine, theirs;
    static ItemGrid grid(const ExchangeState::Rows& rows, const BagCatalog& items);
    // A closed trade is passed through by the host without rebuilding any grids.
    static std::optional<Exchange> screen(const ExchangeState& state, std::int64_t money,
                                         const ItemGrid& bag, const BagCatalog& items);
};
struct StallPoses {
    struct Actor { std::int64_t hp; CharacterTravel& posture; Motion& motion; };
    using Actors = std::unordered_map<std::int64_t,Actor>;
    using Names = std::unordered_map<std::int64_t,std::string>;
    static void stop(CharacterTravel& posture, Motion& motion, bool selling);
    static void update(Names& vendors, const Names& nearby, const Actors& players);
};
} // namespace ktmcore::gameplay
