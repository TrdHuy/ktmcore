#include <ktmcore/gameplay/merchant.hpp>
#include <algorithm>

namespace ktmcore::gameplay {
bool SaleOrder::matches(const BagItem& candidate) const {
    auto& a = snapshot.item;
    auto& b = candidate.item;
    return a.db == b.db && a.id == b.id && a.slot == b.slot && a.site == b.site &&
        a.forge == b.forge && a.count == b.count && a.binding == b.binding && a.index == b.index &&
        snapshot.indexed == candidate.indexed && snapshot.strong == candidate.strong &&
        snapshot.series == candidate.series && snapshot.params == candidate.params &&
        snapshot.started == candidate.started && snapshot.expires == candidate.expires &&
        snapshot.bag_name == candidate.bag_name && snapshot.has_params == candidate.has_params;
}
void Merchant::track(std::int64_t now, int mode) {
    if (mode == fight) return;
    fight = mode;
    next = now+interval;
}
bool Merchant::start(std::int64_t now, bool enabled, Goods goods, int map, Position point, ItemId role) {
    if (active || !enabled || now < next) return false;
    next = now+interval;
    if (!Pickup::full(goods)) return false;
    home = {map,point,false};
    owner = role;
    active = intro = true;
    next_message = now;
    return true;
}
bool Merchant::announce(std::int64_t now) {
    if (!active || (selling && !intro) || now < next_message) return false;
    intro = false;
    next_message = now+1000;
    return true;
}
bool Merchant::eligible(const BagItem& row, const ItemSpec& item) {
    // Slot zero is equipped. Never queue a worn item.
    return row.item.slot < 0 && row.item.site == 0 && row.item.forge <= 0 &&
           item.record.equipment && item.bind_type < 3;
}
bool Merchant::below(const std::optional<StarScore>& score, int threshold) {
    return score && score->units/2.0 < threshold;
}
void Merchant::collect(BagRows goods, const ItemSpecs& items, const Rating& rating, int threshold, std::int64_t now) {
    collect(goods,items,
            [&](const BagItem& row, const ItemSpec& item) { return rating.calculate(item,row.item.forge,row.params); },
            [&](const BagItem& row, const ItemSpec& item) { return rating.label(item,row.item.forge); },
            threshold,now);
}
void Merchant::collect(BagRows goods, const ItemSpecs& items, const Score& score, const Label& label,
                       int threshold, std::int64_t now) {
    if (!active || selling) return;
    pending.clear();
    for (auto& row : goods) {
        auto entry = items.find(row.item.id);
        if (entry == items.end() || !eligible(row,entry->second)) continue;
        auto& item = entry->second;
        if (below(score(row,item),threshold)) pending.push_back({row.item.db,owner,row,label(row,item)});
    }
    ready(now);
}
void Merchant::ready(std::int64_t now) {
    due = now;
    selling = true;
    had_items = false;
}
Merchant::Intent Merchant::tick(std::int64_t now, bool sort, bool& enabled, BagRows goods) {
    if (!active || !selling || now < due) return {};
    while (!pending.empty()) {
        auto order = std::move(pending.front());
        pending.pop_front();
        if (std::none_of(goods.begin(),goods.end(),[&](auto& row){ return order.matches(row); })) continue;
        due = now+1000;
        had_items = true;
        return order;
    }
    auto result = home;
    result.sort = had_items && sort;
    returning = true;
    target = home.point;
    // The guard after the trip counts all rows, including equipped items.
    if (goods.size() >= 100) enabled = false;
    selling = false;
    return result;
}
void Merchant::stop() {
    returning = active = selling = false;
    target.reset();
    pending.clear();
    home = {};
    owner = -1;
    fight = 0;
}
} // namespace ktmcore::gameplay
