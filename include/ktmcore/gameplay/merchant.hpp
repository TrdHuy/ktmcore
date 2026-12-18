#pragma once
#include <ktmcore/gameplay/rating.hpp>
#include <functional>

namespace ktmcore::gameplay {
struct SaleOrder {
    ItemId sell{}, owner{};
    BagItem snapshot;
    std::string label;
    bool matches(const BagItem& candidate) const;
};
struct ReturnTrip { int map{}; Position point{}; bool sort{}; };
struct Merchant {
    static constexpr int interval = 10000, npc = 6781;
    using Intent = std::variant<std::monostate,SaleOrder,ReturnTrip>;
    std::int64_t next{}, due{}, owner = -1, next_message{};
    int fight{};
    bool active{}, selling{}, had_items{}, returning{}, intro{};
    std::optional<Position> target;
    ReturnTrip home{};
    std::deque<SaleOrder> pending;
    void track(std::int64_t now, int mode);
    bool start(std::int64_t now, bool enabled, Goods goods, int map, Position point, ItemId role = -1);
    bool announce(std::int64_t now);
    static bool eligible(const BagItem& row, const ItemSpec& item);
    static bool below(const std::optional<StarScore>& score, int threshold);
    void collect(BagRows goods, const ItemSpecs& items, const Rating& rating, int threshold, std::int64_t now);
    // The same queue with a host rating: score and label one bag row.
    using Score = std::function<std::optional<StarScore>(const BagItem&, const ItemSpec&)>;
    using Label = std::function<std::string(const BagItem&, const ItemSpec&)>;
    void collect(BagRows goods, const ItemSpecs& items, const Score& score, const Label& label,
                 int threshold, std::int64_t now);
    void ready(std::int64_t now);
    // The caller checks ownership, online and gameplay state before ticking.
    Intent tick(std::int64_t now, bool sort, bool& enabled, BagRows goods);
    void stop();
};
} // namespace ktmcore::gameplay
