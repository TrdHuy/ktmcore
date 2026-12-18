#include <ktmcore/gameplay/upgrades.hpp>
#include <ktmcore/gameplay/tasks.hpp>
#include <algorithm>
#include <charconv>
#include <cmath>

namespace ktmcore::gameplay {
namespace {
using std::int64_t;
std::optional<int> number(std::string_view text) {
    auto first = text.find_first_not_of(" \t\r\n");
    if (first == text.npos) return {};
    text = text.substr(first,text.find_last_not_of(" \t\r\n")-first+1);
    if (text.starts_with('+')) {
        text.remove_prefix(1);
        if (text.starts_with('-')) return {};
    }
    auto end = text.data()+text.size();
    int result{};
    auto parsed = std::from_chars(text.data(),end,result);
    if (parsed.ec != std::errc{} || parsed.ptr != end) return {};
    return result;
}
UpgradeUpdate error(std::string warning) {
    UpgradeUpdate out;
    out.warning = std::move(warning);
    return out;
}
}
bool UpgradeItem::equipment() const { return genre >= 1 && genre <= 4; }
bool UpgradeItem::crystal() const {
    return category == 0 && genre == 18 && detail == 1 && (particular == 1 || particular == 114);
}
bool UpgradeItem::signet() const { return equipment() && detail == 16; }
BagCatalog Upgrades::definitions(BagRows goods) const {
    BagCatalog catalog;
    for (auto& row : goods)
        if (items.contains(row.item.id)) catalog.try_emplace(row.item.id,items.at(row.item.id).record);
    return catalog;
}
int Upgrades::limit(ItemId id) const {
    auto& item = items.at(id);
    if (item.level <= 3) return 4;
    if (item.level <= 6) return 8;
    if (item.level <= 8) return 12;
    if (item.level <= 9) return 14;
    return item.artifact || std::any_of(recipes.begin(),recipes.end(),[&](auto& r){ return r.product == id; }) ? 16 : 14;
}
void UpgradePanel::clear() {
    opened = free_mode = false;
    target = recipe = -1;
    kind = 0;
    stock.clear();
    slots.clear();
    hidden.clear();
}
void UpgradePanel::remove(int index, bool manual) {
    if (index == equipment_slot) target = -1;
    if (mode == level_up && (index == equipment_slot || index == recipe_slot)) {
        recipe = -1;
        // The legacy UI omits the stones until reopened. Inventory remains unchanged.
        if (manual) for (auto [slot,id] : slots) hidden.insert(id);
        slots.clear();
    } else slots.erase(index);
}
bool UpgradePanel::chosen(ItemId id) const {
    return std::any_of(slots.begin(),slots.end(),[&](auto& pair){return pair.second == id;});
}
std::vector<ItemId> UpgradePanel::options(const Upgrades& data) const {
    auto gear = BagGrid::find(stock,target);
    auto scroll = BagGrid::find(stock,recipe);
    if (!gear || !scroll) return {};
    std::vector<ItemId> products;
    for (auto row : data.recipes)
        if (row.source == gear->item.id && row.recipe == scroll->item.id) products.push_back(row.product);
    return products;
}
void UpgradePanel::sync(BagRows goods, const Upgrades& data) {
    stock = BagGrid::stock(goods,data.definitions(goods));
    auto gear = BagGrid::find(stock,target);
    if (mode == level_up) {
        if (!gear || std::none_of(data.recipes.begin(),data.recipes.end(),[&](auto r){return r.source == gear->item.id;}))
            remove(equipment_slot,false);
        else if (auto products = options(data); products.empty()) remove(recipe_slot,false);
        else if (std::size_t(kind) >= products.size()) kind = 0;
    } else if (!gear || !(mode == signet ? data.items.at(gear->item.id).signet() : data.items.at(gear->item.id).equipment()))
        target = -1;
    std::erase_if(slots,[&](auto& pair){
        auto row = BagGrid::find(stock,pair.second);
        return !row || (mode == signet ? row->item.id != 506 : !data.items.at(row->item.id).crystal());
    });
}
bool UpgradePanel::allowed(ItemId id, const Upgrades& data) const {
    auto row = BagGrid::find(stock,id);
    if (!row || hidden.contains(id) || id == target || id == recipe || chosen(id)) return false;
    auto& item = data.items.at(row->item.id);
    if (item.equipment())
        return std::any_of(data.recipes.begin(),data.recipes.end(),[&](auto r){return r.source == row->item.id;});
    auto gear = BagGrid::find(stock,target);
    if (!gear) return false;
    if (recipe != -1) return item.crystal();
    return std::any_of(data.recipes.begin(),data.recipes.end(),[&](auto r){
        return r.source == gear->item.id && r.recipe == row->item.id;
    });
}
std::string UpgradePanel::validate(ItemId id, const Upgrades& data) const {
    auto row = BagGrid::find(stock,id);
    if (!row || !data.items.contains(row->item.id)) return "Trang bị không tồn tại!";
    auto& item = data.items.at(row->item.id);
    if (!item.equipment() || item.detail < 1 || item.detail > 11) return "Trang bị này không thể cường hóa!";
    if (row->item.forge >= data.limit(row->item.id)) return "Trang bị này đã cường hóa tới cấp độ tối đa!";
    return {};
}
std::string UpgradePanel::add(ItemId id, const Upgrades& data) {
    if (mode == level_up && !allowed(id,data)) return {};
    auto row = BagGrid::find(stock,id);
    if (!row) return mode == signet ? "Vật phẩm không tồn tại!" : "Trang bị không tồn tại!";
    auto& item = data.items.at(row->item.id);
    if (mode == level_up && !item.equipment() && recipe == -1) {
        recipe = id;
        if (options(data).size() == 1) kind = 0;
        return {};
    }
    if (mode == signet ? row->item.id == 506 : item.crystal()) {
        if (chosen(id)) return {};
        for (int i = 0; i < capacity; ++i)
            if (slots.emplace(i,id).second) return {};
        if (mode == level_up) return "Ô Huyền Tinh đã đầy!";
        hidden.insert(id);
        return mode == signet ? "Danh sách Ngũ Hành Hồn Thạch đặt vào đã đầy, không thể đặt thêm vào!" :
                                "Túi Huyền Tinh đã đầy, không thể đặt thêm vào!";
    }
    if (target != -1)
        return mode == signet ? "Hãy gỡ Ngũ Hành Ấn hiện tại xuống trước!" : "Hãy gỡ trang bị hiện tại xuống trước!";
    if (mode == signet && !item.signet()) return "Chỉ có thể cường hóa Ngũ Hành Ấn!";
    if (mode == enhance) {
        auto warning = validate(id,data);
        if (!warning.empty()) return warning;
    }
    target = id;
    return {};
}
int64_t UpgradePanel::quantity() const {
    int64_t count = 0;
    for (auto [index,id] : slots)
        if (auto row = BagGrid::find(stock,id)) count += row->item.count;
    return count;
}
std::string UpgradePanel::preview(const Upgrades& data) const {
    auto row = BagGrid::find(stock,target);
    if (!row || !row->params.contains(kind)) return {};
    std::string_view pair = row->params.at(kind);
    auto separator = pair.find('|');
    if (separator == pair.npos) return {};
    auto first = number(pair.substr(0,separator));
    pair.remove_prefix(separator+1);
    auto second = number(pair.substr(0,pair.find('|')));
    if (!first || !second || !data.experience.contains(*first)) return {};
    int level = *first;
    int64_t xp = *second;
    auto label = [&]{
        return "+"+std::to_string(level)+" ("+std::to_string(xp)+"/"+std::to_string(data.experience.at(level))+")";
    };
    auto current = label();
    xp += quantity()*10;
    while (data.experience.contains(level)) {
        auto cost = data.experience.at(level);
        if (cost <= 0) break;
        if (xp < cost) return current+" => "+label();
        xp -= cost;
        if (level == INT32_MAX) break;
        ++level;
    }
    return current;
}
ForgeQuote UpgradePanel::requirement(const Upgrades& data) const {
    auto row = BagGrid::find(stock,target);
    if (!row || !data.items.contains(row->item.id)) return {};
    auto& item = data.items.at(row->item.id);
    if (!item.equipment()) return {};
    int64_t need = 0, factor = 1;
    for (auto [step,value] : data.steps)
        if (int64_t(step)-1 == row->item.forge) { need = value; break; }
    for (auto [detail,rate] : data.types)
        if (detail == item.detail) { factor = rate/100; break; }
    auto cost = need*factor;
    if (cost <= 0) return {};
    int64_t total = 0;
    for (auto [index,id] : slots) {
        auto stone = BagGrid::find(stock,id);
        if (!stone || !data.items.contains(stone->item.id)) return {};
        auto& stone_item = data.items.at(stone->item.id);
        if (stone_item.crystal()) total += stone_item.value;
    }
    auto money = int64_t(double(cost)*.1);
    return {money,int64_t(std::floor(double(total)/double(cost-money)*100))};
}
ForgeQuote UpgradePanel::level_price(const Upgrades& data) const {
    auto products = options(data);
    if (std::size_t(kind) >= products.size()) return {};
    ForgeQuote result;
    result.count = products.size();
    auto& gear = BagGrid::find(stock,target)->item;
    auto product = products[std::size_t(kind)];
    if (data.items.contains(product)) {
        auto& preview = result.product.emplace();
        preview.item = {-1,product,-1,gear.forge,0,1,1,-1};
        preview.strong = 100;
        preview.series = data.items.at(product).series;
    }
    if (gear.forge <= 0) {
        result.rate = 100;
        return result;
    }
    double value = 0;
    for (auto [step,amount] : data.steps)
        if (step <= gear.forge) value += double(amount);
    for (auto [detail,rate] : data.types)
        if (detail == data.items.at(gear.id).detail) { value *= double(rate)/100; break; }
    if (value <= 0) return result;
    float restore = gear.forge == 12 || gear.forge == 13 ? .03f :
                    gear.forge >= 14 && gear.forge <= 16 ? .05f : 0.f;
    result.money = int64_t(value*.1f-value*restore);
    int64_t total = 0;
    for (auto [index,id] : slots)
        if (auto stone = BagGrid::find(stock,id)) total += data.items.at(stone->item.id).value;
    result.rate = int64_t(std::floor((value*8+double(total)*10)/(value*9)*100));
    return result;
}
ForgeQuote UpgradePanel::quote(const Upgrades& data) const {
    if (mode == level_up) return level_price(data);
    if (mode == signet || slots.empty() || !validate(target,data).empty()) return {};
    return requirement(data);
}
UpgradeUpdate UpgradePanel::submit(const UpgradeSession& session, const Upgrades& data) const {
    UpgradeUpdate result;
    auto& order = result.request.emplace();
    order.command = mode;
    order.order.item = target;
    if (mode == signet) {
        if (target == -1) return error("Hãy đặt vào Ngũ Hành Ấn!");
        if (quantity() <= 0) return error("Hãy đặt vào Ngũ Hành Hồn Thạch!");
        order.order.kind = kind;
    } else if (mode == level_up) {
        auto price = quote(data);
        if (price.rate > 120) return error("Bạn đã đặt vào quá nhiều Huyền Tinh, xin đừng lãng phí!");
        if (price.rate < 100 || !price.product) return {};
        order.order.recipe = recipe;
        order.order.product = price.product->item.id;
    } else {
        if (target == -1) return error("Hãy đặt vào trang bị cần cường hóa!");
        auto warning = validate(target,data);
        if (!warning.empty()) return error(warning);
        order.order.currency = kind;
        if (free_mode) return result;
        if (slots.empty()) return error("Hãy đặt vào Huyền Tinh!");
        auto price = quote(data);
        if (price.rate < 10) return error("Tỷ lệ cường hóa quá thấp!");
        if (price.rate >= 120) return error("Tỷ lệ cường hóa quá cao, xin đừng lãng phí Huyền Tinh!");
        if (!kind && session.locked < price.money) return error("Số bạc khóa mang theo không đủ để cường hóa!");
        if (kind == 1 && session.money < price.money) return error("Số bạc mang theo không đủ để cường hóa!");
    }
    for (auto [index,id] : slots)
        if (index >= 0 && index < capacity) order.order.stones.push_back(id);
    return result;
}
ForgeSelection::Slots UpgradePanel::inputs() const {
    auto selected = slots;
    if (mode == level_up && recipe != -1) selected[recipe_slot] = recipe;
    return selected;
}
ForgeCell UpgradePanel::describe(const BagItem& row, const Upgrades& data) const {
    auto& item = data.items.at(row.item.id);
    auto title = item.record.name;
    if (mode != signet && item.equipment() && row.item.forge > 0) title += " +"+std::to_string(row.item.forge);
    bool enabled = item.equipment() || (mode == signet ? row.item.id == 506 : item.crystal());
    return {row,ForgeSelection::key(row),title,item.record.icon,enabled};
}
UpgradeView UpgradePanel::view(const Upgrades& data) const {
    UpgradeView result;
    result.kind = kind;
    result.owner = owner;
    result.selection = ForgeSelection::snapshot(target,inputs(),stock,kind);
    if (mode == signet) result.preview = preview(data);
    else {
        auto price = quote(data);
        result.count = price.count;
        result.preview = std::to_string(price.rate)+"%";
        result.fee = Tasks::money(price.money);
        result.ready = price.rate >= 100 && price.product.has_value();
        if (price.product) result.product = describe(*price.product,data);
    }
    for (auto& row : stock) {
        auto id = row.item.db;
        if (id == target) result.target = describe(row,data);
        else if (mode == level_up && id == recipe) {
            result.recipe = describe(row,data);
            result.recipe->enabled = true;
        } else if (!chosen(id) && !hidden.contains(id)) {
            auto& entry = result.bag.emplace_back(describe(row,data));
            if (mode == level_up) entry.enabled = allowed(id,data);
        }
    }
    for (auto [index,id] : slots)
        if (auto row = BagGrid::find(stock,id)) result.stones.emplace(index,describe(*row,data));
    std::stable_sort(result.bag.begin(),result.bag.end(),[](auto& a,auto& b){return a.row.item.index < b.row.item.index;});
    return result;
}
UpgradeUpdate UpgradePanel::tick(const UpgradeSession& session, const Upgrades& data, std::span<const ForgeEvent> events) {
    UpgradeUpdate result;
    bool dirty = false;
    auto window = mode == signet ? "UISignetEnhance" : mode == level_up ? "UIEquipLevelUp" : "UIEnhance";
    for (auto& w : session.windows) {
        if (w.name != window) continue;
        if (!w.open) {
            clear();
            result.close = true;
        } else if (!opened) {
            opened = true;
            owner = session.owner;
            result.opening = dirty = true;
            free_mode = mode == enhance && w.arg == 1000;
            result.close = false;
        }
    }
    if (!opened) return result;
    auto close = [&]{
        clear();
        return UpgradeUpdate{true};
    };
    if (session.owner != owner) return close();
    for (auto& reply : session.replies)
        if (mode == level_up && reply.command == mode && reply.result.close) return close();
    if (dirty || session.changed) {
        sync(session.goods,data);
        dirty = true;
    }
    for (auto& reply : session.replies) {
        if (mode == level_up || reply.command != mode || !reply.result.clear) continue;
        slots.clear();
        if (reply.result.refresh) sync(session.goods,data);
        result.flash = reply.result.effect;
        dirty = true;
    }
    if (!events.empty()) {
        auto items = data.definitions(session.goods);
        for (auto& event : events) {
            if (event.action == ForgeEvent::add || event.action == ForgeEvent::remove) result.dismiss_item = true;
            if (!event.check(owner,session.goods,items,target,inputs(),kind)) {
                sync(session.goods,data);
                dirty = true;
                continue;
            }
            if (event.action == ForgeEvent::close) return close();
            if (event.action == ForgeEvent::choose_kind) {
                if (mode != level_up || std::size_t(event.index) < options(data).size()) kind = event.index;
            } else if (event.action == ForgeEvent::add) {
                auto warning = add(event.id,data);
                if (!warning.empty()) {
                    result.dismiss_item = false;
                    result.warning = warning;
                    if (mode != level_up) dirty = true;
                    continue;
                }
            } else if (event.action == ForgeEvent::remove) remove(event.index,true);
            else if (event.action == ForgeEvent::submit) {
                auto output = submit(session,data);
                if (result.warning.empty()) result.warning = output.warning;
                if (!result.request) result.request = output.request;
                continue;
            }
            dirty = true;
        }
    }
    if (dirty) result.view = view(data);
    return result;
}
} // namespace ktmcore::gameplay
