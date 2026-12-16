#include <ktmcore/protocol/inventory.hpp>
#include <algorithm>
#include <array>

namespace ktmcore::protocol {
using std::int64_t;
using std::to_string;

std::string sale(int64_t role, int64_t owner, int64_t actor, int64_t db, Item item, bool same_snapshot) {
    if (role <= 0 || role != owner || actor != role || db <= 0 || item.db != db ||
        !same_snapshot || item.slot >= 0 || item.site != 0 || item.forge > 0 || item.count <= 0) return {};
    return to_string(role) + ":" + to_string(db);
}

bool current(int64_t actor, Item item, ItemCheck expected) {
    if (item.db != expected.db || item.id != expected.id || item.count <= 0 ||
        item.count != expected.count || item.index != expected.index ||
        item.binding != expected.binding) return false;
    if (!expected.worn) return item.site == 0 && item.slot < 0;
    const auto worn = *expected.worn;
    return actor == worn.role && item.slot == worn.slot && item.site == worn.site &&
        ((item.slot >= 0 && item.slot < 17) || (item.slot >= 100 && item.slot < 117));
}

std::string modify(int64_t role, int64_t actor, Item item, ItemCheck expected,
                   Action action, bool confirmed, int64_t amount) {
    if (role != actor || !current(actor,item,expected)) return {};
    const auto ids = ":" + to_string(item.db) + ":" + to_string(item.id) + ":";
    if (expected.worn) {
        if (action != Action::unequip) return {};
        return to_string(role) + ":2" + ids + to_string(item.slot >= 100 ? item.slot + 1000 : -1)
            + ":" + to_string(item.site) + ":1:-1:";
    }
    int kind;
    int64_t position = -1;
    std::string extra;
    switch (action) {
    case Action::equip:
        if (!expected.position || (!item.binding && !confirmed)) return {};
        position = *expected.position;
        item.count = 1;
        kind = 1;
        break;
    case Action::discard:
        if (item.binding || !confirmed) return {};
        kind = 0;
        break;
    case Action::split:
        if (amount < 1 || amount >= item.count) return {};
        item.count -= amount;
        extra = to_string(amount);
        kind = 6;
        break;
    default: return {};
    }
    return to_string(role) + ":" + to_string(kind) + ids + to_string(position) + ":0:" +
           to_string(item.count) + ":" + to_string(item.index) + ":" + extra;
}

std::optional<Appearance> appearance(int64_t local, int64_t id, int64_t slot, std::optional<Art> art) {
    if (id <= 0) return {};
    if (slot == -1) {
        if (!art || art->item <= 0) return {};
        slot = art->slot;
    } else art.reset();
    if (slot < 0) return {};
    if (local == id) return Appearance{true,slot,art,-1,false};
    constexpr std::array slots{1,3,0,15,10};
    const auto it = std::find(slots.begin(),slots.end(),slot);
    if (it == slots.end()) return {};
    return Appearance{false,slot,art,static_cast<int>(it - slots.begin()),slot == 3};
}

serialization::Object property_delta(const serialization::Object& update) {
    serialization::Object result;
    for (const auto& entry : update) {
        switch (entry.first) {
        case 2: case 10: case 8: case 13: case 12: case 14:
            result.push_back(entry);
            break;
        default: break;
        }
    }
    return result;
}

serialization::Object submission(bool gear, serialization::Value item,
                                 serialization::Value rows, serialization::Value tag) {
    serialization::Object fields;
    if (gear) fields.emplace_back(1,std::move(item));
    fields.emplace_back(gear ? 2 : 1,std::move(rows));
    fields.emplace_back(gear ? 3 : 2,std::move(tag));
    return fields;
}

bool accepts_window(std::span<const WindowRule> rules, std::string_view name, std::size_t count, bool close) {
    for (const auto& rule : rules) {
        if (rule.name == name) return close ? rule.closable : count >= rule.minimum_args;
    }
    return false;
}
} // namespace ktmcore::protocol
