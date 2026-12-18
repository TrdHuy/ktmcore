#pragma once
#include <ktmcore/gameplay/commerce.hpp>
#include <ktmcore/gameplay/rating.hpp>

namespace ktmcore::gameplay {
struct ShopItem {
    ItemSpec item;
    std::int64_t price{}, coupon_value{};
    int particular{};
    bool can_sell(std::int64_t forge) const;
};
struct ShopListing {
    ItemId id{}, item{}, payment{};
    int series{}, binding{}, minutes{}, limit{};
    std::int64_t guild{}, price{}, remaining{};
};
struct ShopTab {
    std::string name;
    ItemId id{};
    int currency{}, percent{};
    std::int64_t expires_ms{};
    std::vector<ShopListing> rows;
    Stock returns;
};
struct ShopOffer {
    ShopListing listing;
    BagItem source;
    std::string name, unit_text, old_text, exchange, icon, exchange_icon;
    int currency{};
    std::int64_t price{}, original{}, maximum{}, duration_ms{};
    bool discount{}, exists{}, unbound{};
    std::map<ItemId,std::int64_t> prices;
    std::map<ItemId,std::string> display_prices;
    void update_funds(std::span<const std::int64_t> funds);
};
struct ShopView {
    bool open{};
    std::string name;
    ItemId id{};
    int currency{};
    std::vector<ShopOffer> offers;
    StallEntries returns;
};
struct ShopProduct {
    std::string id, name, hint, icon;
    bool recommended{};
    std::int64_t price{};
    std::string amount{};
};
struct ShopCatalog {
    struct Coupon { BagItem source; std::string name, icon; std::int64_t discount; };
    std::array<std::vector<ShopView>,2> groups;
    std::vector<ShopProduct> products;
    std::vector<std::int64_t> funds;
    std::vector<Coupon> coupons;
    void balance(std::span<const std::int64_t> updated);
};
struct ShopCounter {
    struct SaleKey { ItemId owner, kind; std::int64_t index, count, binding, forge; };
    struct Restored { BagItem source; std::string cost; };
    ItemGrid bag;
    bool reload{};
    std::map<ItemId,SaleKey> sell;
    std::map<ItemId,BagItem> cards;
    std::vector<Restored> buyback;
};
struct StallDisplay {
    enum Mode { name, buy, sell } mode{};
    ItemId vendor{};
    std::string title;
    StallEntries items, listed;
};
struct StallApproach {
    bool open{};
    std::optional<Position> walk{};
    std::string warning{};
};
struct Shop {
    using Funds = std::span<const std::int64_t>;
    using Groups = std::array<std::vector<ShopTab>,2>;
    // Host supplies local clock snapshots. Expiries use the same epoch as the tab.
    std::int64_t local_unix_seconds{}, local_ms{};
    std::unordered_map<ItemId,ShopItem> items;
    static std::int64_t cost(std::int64_t price, int quantity, std::int64_t discount);
    ShopOffer offer(const ShopTab& tab, const ShopListing& row, Funds funds, std::int64_t duration = 0) const;
    BagItem preview(const ShopListing& row, bool token = false) const;
    ShopView view(const ShopTab& tab, bool open, Funds funds, bool npc = true) const;
    StallEntries stock(BagRows goods, bool recover) const;
    ShopCounter counter(ItemId owner, const ItemGrid& bag, bool reload, const ShopTab* tab, bool open) const;
    ShopCatalog catalog(const Groups& tabs, std::span<const ShopProduct> products, Funds funds, BagRows goods) const;
    void replace_coupons(ShopCatalog& catalog, BagRows goods) const;
    StallDisplay stall(StallDisplay::Mode mode, ItemId vendor, std::string title, const std::string& fallback,
                       BagRows listings, const std::map<ItemId,std::int64_t>& prices, BagRows goods,
                       const Rating* rating = nullptr) const;
    static StallApproach approach(Position hero, Position seller, const Navigation& terrain);
};
} // namespace ktmcore::gameplay
