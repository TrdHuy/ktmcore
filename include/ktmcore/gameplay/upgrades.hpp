#pragma once
#include <ktmcore/gameplay/bag.hpp>
#include <ktmcore/protocol/forge.hpp>

namespace ktmcore::gameplay {
struct UpgradeItem {
    BagRecord record;
    int genre{}, category{}, detail{}, particular{}, level{}, series{};
    std::int64_t value{};
    bool artifact{};
    int binding{};
    std::int64_t make_cost{};
    bool equipment() const;
    bool crystal() const;
    bool signet() const;
};
struct Upgrades {
    struct Recipe { ItemId source, recipe, product; };
    std::vector<Recipe> recipes;
    std::unordered_map<ItemId,UpgradeItem> items;
    std::vector<std::pair<int,std::int64_t>> steps, types;
    std::map<int,std::int64_t> experience;
    BagCatalog definitions(BagRows goods) const;
    int limit(ItemId id) const;
};
struct ForgeQuote {
    std::int64_t money{}, rate{};
    std::optional<BagItem> product{};
    std::size_t count{};
};
struct ForgeCell {
    BagItem row;
    ForgeKey key;
    std::string name, icon;
    bool enabled{};
};
struct UpgradeView {
    int kind{};
    ItemId owner{};
    std::string preview, fee;
    std::size_t count{};
    bool ready{};
    std::optional<ForgeSelection> selection;
    std::optional<ForgeCell> target, recipe, product;
    std::map<int,ForgeCell> stones;
    std::vector<ForgeCell> bag;
};
struct UpgradeSession {
    struct Window { std::string name; bool open; int arg{}; };
    struct Reply { int command; protocol::ForgeResult result; };
    ItemId owner{};
    std::int64_t money{}, locked{};
    BagRows goods{};
    bool changed{};
    std::vector<Window> windows;
    std::vector<Reply> replies;
};
struct UpgradeRequest {
    int command{};
    protocol::ForgeOrder order{};
};
struct UpgradeUpdate {
    bool close{}, opening{};
    std::optional<bool> flash{}, dismiss_item{};
    std::string warning{};
    std::optional<UpgradeRequest> request{};
    std::optional<UpgradeView> view{};
};
struct UpgradePanel {
    enum Mode { enhance = 50047, signet = 50075, level_up = 50137 };
    explicit UpgradePanel(Mode operation) : mode(operation) {}
    static constexpr int capacity = 15, equipment_slot = -1, recipe_slot = -3;
    Mode mode;
    ItemId owner{}, target = -1, recipe = -1;
    int kind{};
    bool opened{}, free_mode{};
    Stock stock;
    ForgeSelection::Slots slots;
    std::unordered_set<ItemId> hidden;
    void clear();
    void remove(int index, bool manual);
    void sync(BagRows goods, const Upgrades& data);
    std::vector<ItemId> options(const Upgrades& data) const;
    bool allowed(ItemId id, const Upgrades& data) const;
    std::string validate(ItemId id, const Upgrades& data) const;
    std::string add(ItemId id, const Upgrades& data);
    std::int64_t quantity() const;
    std::string preview(const Upgrades& data) const;
    ForgeQuote requirement(const Upgrades& data) const;
    ForgeQuote quote(const Upgrades& data) const;
    UpgradeUpdate submit(const UpgradeSession& session, const Upgrades& data) const;
    ForgeSelection::Slots inputs() const;
    ForgeCell describe(const BagItem& row, const Upgrades& data) const;
    UpgradeView view(const Upgrades& data) const;
    UpgradeUpdate tick(const UpgradeSession& session, const Upgrades& data, std::span<const ForgeEvent> events);
private:
    bool chosen(ItemId id) const;
    ForgeQuote level_price(const Upgrades& data) const;
};
} // namespace ktmcore::gameplay
