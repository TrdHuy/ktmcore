#pragma once
#include <ktmcore/gameplay/upgrades.hpp>
#include <functional>

namespace ktmcore::gameplay {
struct CrystalQuote {
    std::int64_t fee{};
    ItemId low = -1, high = -1;
    int lo{}, hi{};
};
struct CrystalKey {
    ItemId db, id;
    std::int64_t index, count, binding, forge;
    bool operator==(const CrystalKey&) const = default;
};
struct CrystalIntent {
    enum Action { add, remove, combine, other } action{};
    ItemId owner{}, id{};
    int mode{};
    bool bound{};
    CrystalKey key{};
    std::vector<CrystalKey> keys{};
};
struct CrystalProduct {
    BagItem source;
    std::string name, icon, chance;
    bool unbound{};
};
struct CrystalCard {
    BagItem source;
    std::string name, icon, label;
    std::optional<CrystalIntent> action;
};
struct CrystalView {
    int mode{};
    ItemId owner{};
    bool bound{}, enabled{};
    std::int64_t capacity{};
    std::vector<CrystalKey> keys;
    std::map<std::int64_t,CrystalCard> slots, bag;
    std::vector<CrystalProduct> products;
    std::string fee;
};
struct Crystals {
    enum Mode { compose = 0, split_gear = -1, split_stone = -2, refine = 50138 };
    Mode mode{};
    std::map<int,ItemId> levels;
    std::unordered_set<ItemId> stones, hidden;
    bool bound = true, refined_reset{}, completed_gear{};
    std::int64_t money{}, locked{}, owner{}, fee{}, now_ms{};
    std::function<std::int64_t(std::string_view)> milliseconds;
    int ratio{}, minimum{};
    Stock stock;
    std::map<ItemId,BagItem> slots;
    std::vector<ItemId> preview;
    std::vector<CrystalProduct> products;
    bool configure(std::string_view name, std::span<const int> args,
                   const Upgrades& data, std::span<const ItemId> catalog_order);
    bool accepts_window(std::string_view name, bool open, bool visible, bool enhancing) const;
    int command() const;
    static int probability(std::int64_t weight, std::int64_t total);
    CrystalQuote combine(BagRows rows, bool locked_output, const Upgrades& data) const;
    std::vector<ItemId> split_stones(const BagItem& row, const Upgrades& data, int percent, bool gear) const;
    static std::optional<std::int64_t> refined(const BagItem& row, const UpgradeItem& item,
                                               std::int64_t now_ms, std::int64_t expiry_ms);
    std::optional<std::int64_t> quantity(const BagItem& row, const Upgrades& data) const;
    bool allowed(const BagItem& row, const Upgrades& data) const;
    void sync(const UpgradeSession& session, const Upgrades& data);
    Stock selected() const;
    std::string add(const BagItem& row, const Upgrades& data);
    void remove(int index);
    static CrystalKey identity(const BagItem& row);
    bool current(const CrystalIntent& intent, ItemId actor, BagRows goods, const Upgrades& data) const;
    UpgradeUpdate order(const Upgrades& data) const;
    void complete();
    CrystalView view(const Upgrades& data, std::int64_t capacity = 0);
private:
    void quote_products(BagRows rows, const Upgrades& data);
    CrystalCard card(const BagItem& row, ItemId index, const Upgrades& data) const;
};
} // namespace ktmcore::gameplay
