#include <ktmcore/gameplay/consumables.hpp>
#include <ktmcore/gameplay/combat_state.hpp>
#include <algorithm>
#include <unordered_set>

namespace ktmcore::gameplay {
namespace {
std::int64_t total(Goods goods, ItemId id) {
    std::int64_t sum = 0;
    for (const auto& row : goods) if (row.id == id) sum += row.count;
    return sum;
}

QuickEntry entry(ItemId id, std::int64_t count, std::int64_t binding, const Products& items) {
    QuickEntry value;
    value.id = id;
    if (auto it = items.find(id); it != items.end()) {
        value.name = it->second.name;
        value.icon = it->second.icon;
    }
    value.count = count;
    value.binding = binding;
    value.usable = id > 0;
    value.unbound = id > 0 && binding != 1;
    return value;
}
}

std::optional<Supplies> Consumables::tick(std::int64_t now, const SupplyConfig* config,
                                           std::optional<Goods> goods, const Products& items,
                                           bool food_buff, const Vitals* vitals) {
    if (now < next || !config || !goods) return {};
    next = now + interval_ms::medicine;
    Supplies result;
    if (config->food && now >= food_at) {
        food_at = now + interval_ms::food;
        if (!food_buff) {
            ItemId selected = -1;
            const Consumable* best = nullptr;
            for (const auto& row : *goods) {
                auto it = items.find(row.id);
                if (row.count <= 0 || it == items.end()) continue;
                auto& item = it->second;
                if (!item.life_growth && !item.mana_growth) continue;
                // Both recovery values must strictly improve on the first eligible item.
                if (selected < 0 || (item.life_growth.value_or(0) > best->life_growth.value_or(0) &&
                                     item.mana_growth.value_or(0) > best->mana_growth.value_or(0))) {
                    selected = row.db;
                    best = &item;
                }
            }
            if (selected >= 0) {
                result.uses.push_back({selected});
                result.messages.push_back("Tự dùng thức ăn - " + best->name);
            } else if (now >= warn_food) {
                result.messages.emplace_back("Không tìm thấy thức ăn!");
                warn_food = now + interval_ms::missing;
            }
        }
    }
    if (config->medicine && vitals) {
        std::vector<ItemId> ids;
        std::string missing;
        bool absent = false;
        for (std::size_t i = 0; i < 2; ++i) {
            auto id = config->ids[i];
            if (!items.contains(id) || vitals->limits[i] <= 0) continue;
            if (std::trunc(double(vitals->values[i])*100/double(vitals->limits[i])) > config->thresholds[i])
                continue;
            auto it = std::find_if(goods->begin(),goods->end(),[&](const auto& row) {
                return row.id == id && row.count > 0;
            });
            if (it != goods->end()) ids.push_back(it->db);
            else {
                if (absent) missing += ", ";
                missing += items.at(id).name;
                absent = true;
            }
        }
        if (!ids.empty()) result.uses.push_back(std::move(ids));
        if (absent && now >= warn_medicine) {
            result.messages.push_back("Không tìm thấy " + missing + "!");
            warn_medicine = now + interval_ms::missing;
        }
    }
    return result;
}

void QuickItems::clear() {
    role_ = save_at_ = -1;
    refresh_at_ = 0;
    previous_.reset();
    displayed_.reset();
}

std::vector<QuickEntry> QuickItems::choices(Goods goods, const Products& items) {
    std::vector<QuickEntry> result;
    std::unordered_set<ItemId> seen;
    for (auto& row : goods) {
        auto it = items.find(row.id);
        if (it == items.end() || !it->second.usable() || !seen.insert(row.id).second) continue;
        result.push_back(entry(row.id,0,row.binding,items));
    }
    return result;
}

QuickResult QuickItems::use(ItemId id, Goods goods, const Products& items, bool allowed) {
    QuickResult result;
    for (const auto& row : goods) {
        if (row.id != id) continue;
        if (!allowed) result.warning = "Trong trạng thái bị khống chế không thể sử dụng vật phẩm!";
        else if (!items.contains(id)) result.warning = "Vật phẩm bị lỗi, hãy thông báo với hỗ trợ để được xử lý!";
        else if (!items.at(id).usable()) result.warning = "Vật phẩm này không thể sử dụng được!";
        else result.use = row.db;
        return result;
    }
    result.warning = "Đã hết thuốc!";
    return result;
}

QuickDisplay QuickItems::refresh(QuickSlots& slots, std::optional<Goods> goods,
                                  const Products& items, std::int64_t now) {
    QuickDisplay entries;
    for (std::size_t i = 0; i < 2; ++i) {
        auto& id = slots[i];
        bool same = displayed_ && (*displayed_)[i].id == id;
        auto count = goods ? total(*goods,id) : (same ? (*displayed_)[i].count : 0);
        if (id != -1 && goods && count <= 0) {
            id = -1;
            save_at_ = now + 5000;
        }
        int binding = same && !(*displayed_)[i].unbound ? 1 : 0;
        entries[i] = entry(id,count,binding,items);
        entries[i].flash = goods && id > 0 && previous_ && (*previous_)[i].id == id &&
                           (*previous_)[i].count > count;
    }
    if (goods) previous_ = entries;
    displayed_ = entries;
    refresh_at_ = now + 1000;
    return entries;
}

QuickResult QuickItems::tick(std::int64_t role, QuickSlots* slots, std::optional<Goods> goods,
                             const Products& items, bool allowed, std::span<const QuickEvent> events,
                             std::int64_t now) {
    if (role_ != role) {
        clear();
        role_ = role;
    }
    QuickResult result;
    if (!slots) return result;
    if (!displayed_) result.entries = refresh(*slots,goods,items,now);
    for (auto& event : events) {
        if (!goods || event.slot < 1 || event.slot > 2) continue;
        auto i = std::size_t(event.slot-1);
        auto id = (*displayed_)[i].id;
        if (event.select) {
            if (!items.contains(*event.select)) continue;
            (*slots)[i] = *event.select;
            save_at_ = now + 5000;
            (*displayed_)[i] = entry(*event.select,total(*goods,*event.select),event.binding,items);
            result.entries = displayed_;
        } else if (event.hold || id <= 0) {
            result.options = choices(*goods,items);
            result.slot = event.slot;
        } else {
            auto action = use(id,*goods,items,allowed);
            if (!result.use) result.use = action.use;
            if (result.warning.empty()) result.warning = std::move(action.warning);
        }
    }
    if (now >= refresh_at_) result.entries = refresh(*slots,goods,items,now);
    if (save_at_ >= 0 && now >= save_at_) {
        result.save = true;
        save_at_ = -1;
    }
    return result;
}
} // namespace ktmcore::gameplay
