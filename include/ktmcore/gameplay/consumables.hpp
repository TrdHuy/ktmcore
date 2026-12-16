#pragma once
#include <ktmcore/protocol/inventory.hpp>
#include <array>
#include <vector>
#include <span>
#include <unordered_map>

namespace ktmcore::gameplay {
using ItemId = std::int64_t;
using Goods = std::span<const protocol::Item>;
struct Consumable {
    std::string name, icon;
    bool medicine{}, scripted{};
    std::optional<int> life_growth, mana_growth;
    bool usable() const { return medicine || scripted; }
};
using Products = std::unordered_map<ItemId,Consumable>;

struct SupplyConfig {
    bool food{}, medicine{};
    std::array<ItemId,2> ids{};
    std::array<int,2> thresholds{};
};
struct Vitals {
    std::array<std::int64_t,2> values{}, limits{};
};
struct Supplies {
    std::vector<std::vector<ItemId>> uses;
    std::vector<std::string> messages;
};
struct Consumables {
    std::int64_t next{}, food_at{}, warn_food{}, warn_medicine{};
    std::optional<Supplies> tick(std::int64_t now, const SupplyConfig* config,
                                  std::optional<Goods> goods, const Products& items,
                                  bool food_buff, const Vitals* vitals);
};

using QuickSlots = std::array<ItemId,2>;
struct QuickEntry {
    ItemId id = -1;
    std::string name, icon;
    std::int64_t count{}, binding{};
    bool flash{}, usable{}, unbound{};
};
using QuickDisplay = std::array<QuickEntry,2>;
struct QuickEvent {
    int slot{};
    std::optional<ItemId> select;
    bool hold{};
    std::int64_t binding{};
};
struct QuickResult {
    std::optional<QuickDisplay> entries;
    std::vector<QuickEntry> options;
    int slot{};
    std::optional<ItemId> use;
    std::string warning;
    bool save{};
};

class QuickItems {
public:
    void clear();
    static std::vector<QuickEntry> choices(Goods goods, const Products& items);
    static QuickResult use(ItemId id, Goods goods, const Products& items, bool allowed);
    QuickDisplay refresh(QuickSlots& slots, std::optional<Goods> goods, const Products& items,
                         std::int64_t now);
    QuickResult tick(std::int64_t role, QuickSlots* slots, std::optional<Goods> goods,
                     const Products& items, bool allowed, std::span<const QuickEvent> events,
                     std::int64_t now);
private:
    std::int64_t role_ = -1, refresh_at_{}, save_at_ = -1;
    std::optional<QuickDisplay> previous_, displayed_;
};
} // namespace ktmcore::gameplay
