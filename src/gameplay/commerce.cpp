#include <ktmcore/gameplay/commerce.hpp>
#include <ktmcore/gameplay/tasks.hpp>
#include <algorithm>

namespace ktmcore::gameplay {
ItemGrid ItemGrid::inventory(int capacity, BagRows entries, const Slots& indexed, const BagCatalog& items) {
    ItemGrid bag{capacity};
    for (auto& entry : entries)
        if (entry.item.slot < 0) ++bag.used;
    for (auto& [index,row] : indexed)
        if (index >= 0 && index < capacity && items.contains(row.item.id)) bag.slots[index] = row;
    return bag;
}

Warehouse Warehouse::screen(const WarehouseState& state, const Conditions& conditions,
                            const ItemGrid& bag, const BagCatalog& items) {
    Warehouse result;
    result.owner = state.owner;
    result.open = state.open;
    result.can_move = state.alive && conditions.action_allowed();
    result.money = state.money;
    result.silver = state.silver;
    result.hand_label = Tasks::money(state.money);
    result.store_label = Tasks::money(state.silver);
    if (state.open || state.changed || !state.reload_events.empty()) {
        result.reload = std::find(state.reload_events.begin(),state.reload_events.end(),true) != state.reload_events.end();
        result.bag = bag;
        result.store.capacity = capacity;
        for (auto& row : state.rows) {
            auto& item = row.item;
            if (item.site == 1 && item.count > 0 && item.slot < 0 && item.index >= 0 &&
                item.index < capacity && items.contains(item.id))
                result.store.slots[item.index] = row;
        }
    }
    return result;
}

ItemGrid Exchange::grid(const ExchangeState::Rows& rows, const BagCatalog& items) {
    ItemGrid result{capacity,0,false};
    for (std::size_t i = 0; i < rows.size() && i < capacity; ++i)
        if (rows[i] && items.contains(rows[i]->item.id)) result.slots[std::int64_t(i)] = *rows[i];
    return result;
}

std::optional<Exchange> Exchange::screen(const ExchangeState& state, std::int64_t money,
                                         const ItemGrid& bag, const BagCatalog& items) {
    if (!state.open) return {};
    Exchange result;
    result.full = state.mine.size() > capacity || state.theirs.size() > capacity;
    result.bag = bag;
    result.bag.actions = false;
    result.mine = grid(state.mine,items);
    result.theirs = grid(state.theirs,items);
    result.available = money;
    // Multiply modulo 2^32 before the signed division, including negative results.
    result.tax = std::int32_t(std::uint32_t(state.receive)*10U)/100;
    result.labels = {Tasks::money(state.offer),Tasks::money(state.receive),Tasks::money(result.tax)};
    return result;
}

void StallPoses::stop(CharacterTravel& posture, Motion& motion, bool selling) {
    motion.cancel();
    motion.packet = {};
    motion.held = false;
    posture.cancel();
    posture.seated = selling;
}

void StallPoses::update(Names& vendors, const Names& nearby, const Actors& players) {
    for (auto it = vendors.begin(); it != vendors.end();) {
        auto id = it->first;
        bool live = players.contains(id) && players.at(id).hp > 0;
        if (!live || !nearby.contains(id) || nearby.at(id).empty()) {
            it = vendors.erase(it);
            if (live) stop(players.at(id).posture,players.at(id).motion,false);
        } else ++it;
    }
    for (auto& [id,title] : nearby) {
        if (title.empty() || !players.contains(id) || players.at(id).hp <= 0) continue;
        if (vendors.contains(id) && vendors.at(id) == title) continue;
        stop(players.at(id).posture,players.at(id).motion,true);
        vendors[id] = title;
    }
}
} // namespace ktmcore::gameplay
