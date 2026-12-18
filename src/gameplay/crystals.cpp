#include <ktmcore/gameplay/crystals.hpp>
#include <ktmcore/gameplay/tasks.hpp>
#include <algorithm>
#include <cmath>

namespace ktmcore::gameplay {
namespace {
using std::int64_t;
std::optional<Crystals::Mode> window(std::string_view name) {
    if (name == "UICrystalStoneSynthesis") return Crystals::compose;
    if (name == "UISplitEquipCrystalStones") return Crystals::split_gear;
    if (name == "UISplitCrystalStone") return Crystals::split_stone;
    if (name == "UIEquipRefineToFS") return Crystals::refine;
    return {};
}
UpgradeUpdate warning(std::string message) {
    UpgradeUpdate result;
    result.warning = std::move(message);
    return result;
}
}
bool Crystals::configure(std::string_view name, std::span<const int> args,
                         const Upgrades& data, std::span<const ItemId> catalog_order) {
    auto requested = window(name);
    if (!requested) return false;
    if (*requested == split_gear || *requested == split_stone) {
        if (args.size() < 2) return false;
        minimum = args[0];
        ratio = args[1];
    }
    mode = *requested;
    for (auto id : catalog_order) {
        if (!data.items.contains(id)) continue;
        auto& item = data.items.at(id);
        if (!item.crystal()) continue;
        stones.insert(id);
        levels[item.level*2+item.binding] = id;
    }
    return true;
}
bool Crystals::accepts_window(std::string_view name, bool open, bool visible, bool enhancing) const {
    auto requested = window(name);
    if (!requested) return false;
    if (!open) return visible && *requested == mode && mode != refine;
    if (*requested == compose || *requested == split_gear) return !enhancing;
    return !visible || mode != *requested;
}
int Crystals::command() const {
    if (mode == refine) return refine;
    return mode == compose ? 50048 : 50049;
}
int Crystals::probability(int64_t weight, int64_t total) {
    if (total == 0) return 0;
    float scaled = float(weight)*100.f/float(total);
    return int(std::floor(double(scaled)+.5));
}
CrystalQuote Crystals::combine(BagRows rows, bool locked_output, const Upgrades& data) const {
    CrystalQuote result;
    int64_t total = 0;
    for (auto& row : rows) {
        if (!stones.contains(row.item.id)) return {};
        if (row.item.binding == 1) locked_output = true;
        total += data.items.at(row.item.id).value;
    }
    if (total <= 0) return {};
    for (int level = 12; level > 0; --level) {
        int key = level*2+int(locked_output);
        if (!levels.contains(key)) continue;
        auto low = levels.at(key);
        auto unit = data.items.at(low).value;
        if (low < 0 || unit > total) continue;
        result.fee = total/10;
        result.low = low;
        if (levels.contains(key+2)) result.high = levels.at(key+2);
        if (level == 12) result.hi = 1;
        else {
            if (!stones.contains(result.high)) return {};
            auto left = data.items.at(result.high).value-total;
            auto right = total-unit;
            result.lo = probability(left,left+right);
            result.hi = probability(right,left+right);
        }
        break;
    }
    return result;
}
std::vector<ItemId> Crystals::split_stones(const BagItem& row, const Upgrades& data, int percent, bool gear) const {
    if (!data.items.contains(row.item.id) || !levels.contains(2)) return {};
    auto& item = data.items.at(row.item.id);
    int64_t amount = item.value;
    if (gear) {
        amount = 0;
        for (auto [step,cost] : data.steps)
            if (step <= row.item.forge) amount += cost;
        for (auto [type,rate] : data.types)
            if (type == item.detail) { amount *= rate/100; break; }
    }
    double value = float(amount)*float(double(percent)/100);
    std::vector<ItemId> output;
    for (int pass = 0; pass < 9; ++pass) {
        for (int level = 12; level > 0; --level) {
            int key = 2*level+int(row.item.binding);
            if (!levels.contains(key)) return {};
            auto id = levels.at(key);
            auto unit = double(data.items.at(id).value);
            if (unit <= 0) return {};
            double quotient = gear ? double(float(value/float(unit))) : value/unit;
            auto count = std::floor(quotient);
            if (count <= 1) continue;
            if (level > 4) output.insert(output.end(),std::size_t(count),id);
            value = gear ? double(float(std::fmod(value,float(unit)))) : std::fmod(value,unit);
            break;
        }
        if (value < double(data.items.at(levels.at(2)).value)) break;
    }
    return output;
}
std::optional<int64_t> Crystals::refined(const BagItem& row, const UpgradeItem& item, int64_t now, int64_t expiry) {
    if (!item.record.equipment || row.item.forge > 0) return {};
    auto cost = item.make_cost;
    if (item.detail == 17) {
        if (row.expires.empty()) return cost/1000;
        auto days = int64_t(std::floor(double(expiry-now)/86400000));
        if (days < 1) return {};
        auto total = std::int32_t(std::uint32_t(days)*std::uint32_t(cost));
        return total/30000;
    }
    if (!row.params.contains(3) || row.params.at(3).empty() || row.item.binding == 1 || item.level < 7 ||
        cost < 1000) return {};
    return cost/1000;
}
std::optional<int64_t> Crystals::quantity(const BagItem& row, const Upgrades& data) const {
    if (!data.items.contains(row.item.id)) return {};
    return refined(row,data.items.at(row.item.id),now_ms,
                   row.expires.empty() || !milliseconds ? 0 : milliseconds(row.expires));
}
bool Crystals::allowed(const BagItem& row, const Upgrades& data) const {
    if (mode == refine) return quantity(row,data).has_value();
    if (mode == split_gear) return data.items.contains(row.item.id) && data.items.at(row.item.id).record.equipment;
    return stones.contains(row.item.id);
}
void Crystals::sync(const UpgradeSession& session, const Upgrades& data) {
    owner = session.owner;
    money = session.money;
    locked = session.locked;
    stock = BagGrid::stock(session.goods,data.definitions(session.goods));
    for (auto it = slots.begin(); it != slots.end();) {
        auto live = BagGrid::find(stock,it->second.item.db);
        if (!live || live->item.id != it->second.item.id || !allowed(*live,data)) {
            it = slots.erase(it);
            products.clear();
            fee = 0;
        } else {
            it->second = *live;
            ++it;
        }
    }
    if ((mode == split_gear || mode == split_stone) && !completed_gear)
        preview = slots.empty() ? std::vector<ItemId>{} : split_stones(slots.at(0),data,ratio,mode == split_gear);
}
Stock Crystals::selected() const {
    Stock rows;
    for (auto& [index,row] : slots)
        if (index >= 0 && index < 15) rows.push_back(row);
    return rows;
}
std::string Crystals::add(const BagItem& row, const Upgrades& data) {
    if (!allowed(row,data)) return {};
    if (mode == compose) {
        for (auto& [index,chosen] : slots) if (chosen.item.db == row.item.db) return {};
        for (int i = 0; i < 15; ++i) if (slots.try_emplace(i,row).second) return {};
        hidden.insert(row.item.db);
        return "Túi Huyền Tinh đã đầy, không thể đặt thêm vào!";
    }
    if (!slots.empty())
        return mode == split_stone ? "Hãy gỡ Huyền Tinh hiện tại xuống trước!" : "Hãy gỡ trang bị hiện tại xuống trước!";
    if (mode == split_gear && row.item.forge < minimum)
        return "Chỉ có trang bị sau khi cường hóa cấp "+std::to_string(minimum)+" trở lên mới có thể tách Huyền Tinh!";
    if (mode == split_stone && data.items.at(row.item.id).level < minimum)
        return "Chỉ có Huyền Tinh từ cấp "+std::to_string(minimum)+" trở lên mới có thể tách!";
    slots[0] = row;
    completed_gear = refined_reset = false;
    if (mode != refine) preview = split_stones(row,data,ratio,mode == split_gear);
    return {};
}
void Crystals::remove(int index) {
    slots.erase(index);
    refined_reset = completed_gear = false;
}
CrystalKey Crystals::identity(const BagItem& row) {
    auto& item = row.item;
    return {item.db,item.id,row.indexed ? item.index : -1,item.count,item.binding,item.forge};
}
bool Crystals::current(const CrystalIntent& intent, ItemId actor, BagRows goods, const Upgrades& data) const {
    if (actor != owner || intent.owner != owner || intent.mode != mode) return false;
    if (intent.action == CrystalIntent::remove)
        return slots.contains(intent.id) && identity(slots.at(intent.id)) == intent.key;
    auto live = BagGrid::stock(goods,data.definitions(goods));
    if (intent.action == CrystalIntent::add) {
        auto old = BagGrid::find(stock,intent.id);
        auto now = BagGrid::find(live,intent.id);
        return old && now && identity(*old) == intent.key && identity(*now) == intent.key && allowed(*now,data);
    }
    if (intent.action == CrystalIntent::combine) {
        auto rows = selected();
        if (intent.keys.size() != rows.size() || intent.bound != bound) return false;
        for (std::size_t i = 0; i < rows.size(); ++i) {
            auto now = BagGrid::find(live,rows[i].item.db);
            if (!now || identity(rows[i]) != intent.keys[i] || identity(*now) != intent.keys[i] || !allowed(*now,data))
                return false;
        }
    }
    return true;
}
UpgradeUpdate Crystals::order(const Upgrades& data) const {
    UpgradeUpdate result;
    auto& request = result.request.emplace();
    request.command = command();
    if (mode == compose) {
        auto rows = selected();
        if (rows.empty()) return warning("Hãy đặt vào Huyền Tinh!");
        auto quote = combine(rows,bound,data);
        if (quote.fee <= 0) return warning("Hãy đặt vào tối thiểu 2 viên Huyền Tinh để tiến hành ghép!");
        if ((bound ? locked : money) < quote.fee)
            return warning(std::string(bound ? "Bạc khóa" : "Bạc")+" mang theo không đủ để ghép Huyền Tinh!");
        for (auto& row : rows) request.order.stones.push_back(row.item.db);
        request.order.currency = bound ? 0 : 1;
        return result;
    }
    if (mode == refine && slots.empty()) return warning("Hãy đặt vào trang bị!");
    if (slots.empty())
        return warning(mode == split_gear ? "Hãy đặt vào trang bị cần tách!" : "Hãy đặt vào Huyền Tinh cần tách!");
    auto& row = slots.at(0);
    if (mode == split_gear && row.item.forge < minimum)
        return warning("Chỉ có trang bị sau khi tách cấp "+std::to_string(minimum)+" trở lên mới có thể tách Huyền Tinh!");
    if (mode == split_stone && data.items.at(row.item.id).level < minimum)
        return warning("Chỉ có Huyền Tinh cấp "+std::to_string(minimum)+" trở lên mới có thể tách!");
    request.order.item = row.item.db;
    if (mode != refine) request.order.currency = mode;
    return result;
}
void Crystals::complete() {
    preview.clear();
    products.clear();
    fee = 0;
    refined_reset = mode == refine;
    completed_gear = mode == split_gear;
    if (!completed_gear) slots.clear();
    else if (slots.contains(0))
        if (auto row = BagGrid::find(stock,slots.at(0).item.db)) slots[0] = *row;
}
void Crystals::quote_products(BagRows rows, const Upgrades& data) {
    auto product = [&](ItemId id, int64_t count, bool binding, std::string chance = {}) {
        if (!data.items.contains(id)) return;
        auto& item = data.items.at(id);
        BagItem source;
        source.item = {-1,id,-1,0,0,count,int(binding),-1};
        source.strong = 100;
        source.series = item.series;
        products.push_back({source,item.record.name,item.record.icon,chance,!binding});
    };
    if (mode == refine) {
        products.clear();
        product(506,slots.empty() ? 0 : quantity(slots.at(0),data).value_or(0),false);
    } else if (mode != compose) {
        if (slots.empty()) return;
        products.clear();
        std::map<ItemId,std::size_t> counts;
        for (auto id : preview) {
            auto [it,added] = counts.emplace(id,products.size());
            if (added) product(id,1,true);
            else ++products[it->second].source.item.count;
        }
    } else if (!rows.empty()) {
        auto quote = combine(rows,bound,data);
        fee = quote.fee;
        products.clear();
        if (fee <= 0) return;
        if (stones.contains(quote.low)) product(quote.low,1,bound,std::to_string(quote.lo)+"%");
        if (stones.contains(quote.high)) product(quote.high,1,bound,std::to_string(quote.hi)+"%");
    }
}
CrystalCard Crystals::card(const BagItem& row, ItemId index, const Upgrades& data) const {
    auto& item = data.items.at(row.item.id);
    CrystalCard result{row,item.record.name,item.record.icon,{},{}};
    if (index >= 0 || allowed(row,data)) {
        result.label = index < 0 ? "Đặt lên" : mode == refine ? "Gỡ xuống" : "Tháo xuống";
        result.action = CrystalIntent{index >= 0 ? CrystalIntent::remove : CrystalIntent::add,
                                     owner,index >= 0 ? index : row.item.db,mode,bound,identity(row)};
    }
    return result;
}
CrystalView Crystals::view(const Upgrades& data, int64_t capacity) {
    auto rows = selected();
    CrystalView result;
    result.mode = mode;
    result.owner = owner;
    result.bound = bound;
    result.capacity = capacity;
    result.enabled = mode != refine || !slots.empty() || refined_reset;
    std::unordered_set<ItemId> ids;
    for (auto& row : rows) {
        result.keys.push_back(identity(row));
        ids.insert(row.item.db);
    }
    for (auto& row : stock) {
        auto position = row.indexed ? row.item.index : int64_t(result.bag.size());
        result.capacity = std::max(result.capacity,position+1);
        if (!ids.contains(row.item.db) && !hidden.contains(row.item.db))
            result.bag[position] = card(row,-1,data);
    }
    for (auto& [index,row] : slots) result.slots[index] = card(row,index,data);
    quote_products(rows,data);
    result.products = products;
    result.fee = Tasks::money(fee);
    return result;
}
} // namespace ktmcore::gameplay
