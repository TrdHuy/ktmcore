#include <ktmcore/protocol/commerce.hpp>
#include "fields.hpp"
#include "../text.hpp"
#include <algorithm>
#include <utility>

namespace ktmcore::protocol {
using namespace serialization;
using std::int64_t;
using std::to_string;

namespace {
template<class T> const T* get(const Object& row, int key) {
    const auto value = detail::field(row,key);
    return value ? std::get_if<T>(&value->data) : nullptr;
}
const List& entries(const Object& row, int key) {
    static const List empty;
    const auto list = get<List>(row,key);
    return list ? *list : empty;
}
bool matches(const Object& row, int tag, int64_t expected) {
    const auto value = detail::number(row,tag);
    return value && *value == expected;
}
const Object* find_row(const Object& row, int tag, int64_t id) {
    for (const auto& cell : entries(row,tag))
        if (auto entry = std::get_if<Object>(&cell.data); entry && matches(*entry,1,id)) return entry;
    return nullptr;
}
const int64_t* price(const Object& row, int64_t id) {
    const auto prices = get<Object>(row,6);
    if (!prices || id < INT32_MIN || id > INT32_MAX) return nullptr;
    return detail::number(*prices,static_cast<int>(id));
}
std::string order(int64_t role, int64_t id, int64_t count, int64_t store, int64_t coupon) {
    return to_string(role)+":"+to_string(id)+":"+to_string(count)+":"+to_string(store)+":"+to_string(coupon);
}
} // namespace

std::optional<std::pair<int64_t,std::string>> Stalls::announce(std::string_view text, int64_t role, bool nearby) {
    const auto fields = split_fields(text);
    const auto id = parse_integer(fields[0]);
    if (fields.size() != 2 || !id) return {};
    if (*id == role) title_ = fields[1];
    else if (nearby) return std::pair{*id,std::string(fields[1])};
    return {};
}

void Stalls::visit(int64_t owner) {
    vendor_ = owner;
    browsing_ = confirmed_ = false;
    other_.clear();
    if (pending_ && pending_->mode == StallMode::buy) pending_.reset();
}

void Stalls::clear() {
    *this = Stalls{};
    vendor_ = -1;
}

void Stalls::publish() {
    if (!confirmed_ || !matches(other_,2,vendor_)) return;
    browsing_ = true;
    pending_ = StallView{StallMode::buy,other_};
}

void Stalls::inventory(int64_t role, Object data) {
    const auto id = detail::number(data,2);
    if (!id) return;
    if (*id == role) {
        mine_ = std::move(data);
        if (visible_) pending_ = StallView{StallMode::sell,mine_};
    } else if (*id > 0 && (!vendor_ || *id == vendor_)) {
        vendor_ = *id;
        other_ = std::move(data);
        publish();
    }
}

StallReply Stalls::request(int64_t role, const StallRequest& in, bool riding, bool nearby) {
    int64_t id = -1;
    std::string value;
    switch (in.action) {
    case 0: visit(-1); return {};
    case 1: case 2:
        if (in.action == 2 && mine_.empty()) return {{},StallError::missing_inventory};
        if (riding) return {{},StallError::riding};
        break;
    case 3: visible_ = false; break;
    case 4:
        if (!visible_ || in.price < 1 || in.price > 10000000) return {};
        id = in.id;
        value = to_string(in.price);
        break;
    case 5:
        if (!visible_ || !price(mine_,in.id)) return {};
        id = in.id;
        break;
    case 6:
        if (in.text.empty()) return {};
        value = in.text;
        break;
    case 7:
        if (!nearby) return {{},StallError::missing_vendor};
        id = in.id;
        visit(id);
        break;
    case 8: {
        auto listed = price(other_,in.id);
        if (!browsing_ || !listed || *listed != in.price || in.vendor != vendor_) return {};
        const auto& items = entries(other_,5);
        if (std::none_of(items.begin(),items.end(),[&](const Value& item) {
            auto row = std::get_if<Object>(&item.data);
            return row && matches(*row,1,in.id) && matches(*row,2,in.kind) && matches(*row,9,in.amount);
        })) return {};
        id = vendor_;
        value = to_string(in.id);
        break;
    }
    default: return {};
    }
    return {to_string(role)+":"+to_string(in.action)+":"+to_string(id)+":"+value};
}

StallReply Stalls::response(std::string_view text, int64_t role, bool riding) {
    auto fields = split_fields(text);
    if (fields.size() < 3 || parse_integer(fields[1]) != role) return {};
    auto status = parse_integer(fields[0]);
    if (!status) return {};
    auto action = fields[2];
    if (action == "1") {
        if (*status >= 0 && !mine_.empty()) pending_ = StallView{StallMode::name,{}};
    } else if (action == "2") {
        if (*status >= 0 && !mine_.empty() && !visible_) {
            visible_ = true;
            pending_ = StallView{StallMode::sell,mine_};
        }
    } else if (action == "3") {
        mine_.clear();
        visible_ = false;
    } else if (action == "7") {
        if (*status < 0) visit(-1);
        else if (vendor_ > 0 && !confirmed_) {
            confirmed_ = true;
            publish();
        }
    } else if (action == "6") return request(role,{.action=2},riding);
    else if (action != "8") return {};
    if (*status < 0) return {{},StallError::server,*status,action.front()-'0'};
    return {};
}

std::optional<StallView> Stalls::snapshot() { return std::exchange(pending_,std::nullopt); }

void Shop::open(Object tab) {
    if (!tab_.empty() || tab.empty()) return;
    if (!get<List>(tab,8)) detail::write(tab,8,Value{List{}});
    tab_ = std::move(tab);
    opening_ = changed_ = true;
}

void Shop::close() {
    tab_.clear();
    opening_ = changed_ = false;
}

void Shop::catalog(Object data) {
    if (!catalog_.empty() || data.empty()) return;
    catalog_ = std::move(data);
    fresh_ = true;
}

void Shop::close_catalog() {
    catalog_.clear();
    fresh_ = false;
}

void Shop::recovered(std::string_view text) {
    auto fields = split_fields(text);
    if (tab_.empty() || fields.size() != 3 || fields[0] != "1" || !parse_integer(fields[1])) return;
    auto id = parse_integer(fields[2]);
    if (!id) return;
    for (auto& [tag,value] : tab_) {
        if (tag != 8) continue;
        auto& rows = std::get<List>(value.data);
        auto it = std::find_if(rows.begin(),rows.end(),[&](const Value& entry) {
            const auto row = std::get_if<Object>(&entry.data);
            return row && matches(*row,1,*id);
        });
        if (it != rows.end()) rows.erase(it);
        break;
    }
    changed_ = true;
}

void Shop::sold(Object row) {
    const auto id = detail::number(row,1);
    if (!id || tab_.empty() || find_row(tab_,8,*id)) return;
    for (auto& [tag,value] : tab_) {
        if (tag != 8) continue;
        std::get<List>(value.data).push_back(Value{std::move(row)});
        changed_ = true;
        break;
    }
}

std::optional<ShopView> Shop::snapshot() {
    if (!changed_) return {};
    changed_ = false;
    return ShopView{std::exchange(opening_,false),tab_};
}

std::optional<Object> Shop::take_catalog() {
    if (!std::exchange(fresh_,false)) return {};
    return catalog_;
}

std::optional<std::string> Shop::buy(int64_t role, int64_t id, int64_t count) const {
    auto store = detail::number(tab_,2);
    if (!store || count <= 0 || !find_row(tab_,3,id)) return {};
    return order(role,id,count,*store,-1);
}

std::optional<std::string> Shop::recover(int64_t role, int64_t id) const {
    auto item = find_row(tab_,8,id);
    if (!item) return {};
    const auto count = detail::number(*item,9);
    if (!count) return {};
    return order(role,id,*count,9999,-1);
}

std::optional<std::string> Shop::sell(int64_t role, int64_t id, Item item, SaleKey key) const {
    if (tab_.empty() || key.owner != role || item.db != id || item.slot >= 0 || item.site != 0 ||
        item.count <= 0 || item.id != key.kind || item.index != key.index || item.count != key.count ||
        item.binding != key.binding || item.forge != key.forge) return {};
    return to_string(role)+":"+to_string(id);
}

std::optional<std::string> Shop::purchase(int64_t role, int64_t id, int64_t count,
                                          int group, int64_t store, int64_t coupon) const {
    if ((group != 1 && group != 2) || count <= 0) return {};
    for (const auto& value : entries(catalog_,group)) {
        auto tab = std::get_if<Object>(&value.data);
        if (tab && matches(*tab,2,store) && find_row(*tab,3,id))
            return order(role,id,count,store,coupon);
    }
    return {};
}

std::optional<std::string> Shop::pack(std::string_view id) const {
    for (const auto& product : entries(catalog_,3)) {
        auto row = std::get_if<Object>(&product.data);
        auto label = row ? get<std::string>(*row,1) : nullptr;
        if (!label || *label != id) continue;
        std::string result = "2024:";
        // The legacy ASCII converter substitutes one question mark per UTF-16 unit.
        for (const unsigned char c : id) {
            if (c < 128) result += static_cast<char>(c);
            else if (c >= 240) result += "??";
            else if (c >= 192) result += '?';
        }
        return result;
    }
    return {};
}

bool Shop::top_up(std::string_view text) {
    const auto end = text.find(':');
    if (end == std::string_view::npos) return false;
    auto field = text.substr(0,end);
    constexpr std::string_view space = " \t\r\n\f\v";
    const auto first = field.find_first_not_of(space);
    if (first == std::string_view::npos) return false;
    field = field.substr(first,field.find_last_not_of(space)-first+1);
    return field.starts_with('-') && field.ends_with('1') &&
           field.substr(1,field.size()-2).find_first_not_of('0') == std::string_view::npos;
}
} // namespace ktmcore::protocol
