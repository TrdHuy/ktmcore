#include <ktmcore/gameplay/shop.hpp>
#include <ktmcore/gameplay/tasks.hpp>
#include <algorithm>
#include <chrono>
#include <cstdio>

namespace ktmcore::gameplay {
namespace {
using std::int64_t;
int64_t percent(int64_t price, int64_t rate) {
    auto product = int64_t(std::uint64_t(rate)*std::uint64_t(price));
    return int64_t(double(product)/100.);
}
std::string datetime(int64_t seconds_since_epoch) {
    using namespace std::chrono;
    auto moment = sys_seconds{seconds(seconds_since_epoch)};
    auto date = floor<days>(moment);
    year_month_day ymd{date};
    hh_mm_ss time{moment-date};
    char buffer[48];
    std::snprintf(buffer,sizeof(buffer),"%04d-%02u-%02u %02d:%02d:%02d",
        int(ymd.year()),unsigned(ymd.month()),unsigned(ymd.day()),int(time.hours().count()),
        int(time.minutes().count()),int(time.seconds().count()));
    return buffer;
}
}
bool ShopItem::can_sell(int64_t forge) const {
    return item.bind_type < 3 && !(item.record.equipment && forge > 0);
}
void ShopOffer::update_funds(std::span<const int64_t> funds) {
    if (listing.guild > 0 || listing.payment > 0) {
        maximum = 1000;
        return;
    }
    int64_t available = 0;
    if (currency >= 0 && currency < 4 && std::size_t(currency) < funds.size() && price > 0) {
        auto value = double(funds[std::size_t(currency)])/double(price);
        available = value >= 0x1p63 ? INT64_MAX : int64_t(value);
    }
    maximum = listing.limit == -1 || listing.limit == 3 ? available : std::min(available,listing.remaining);
}
int64_t Shop::cost(int64_t price, int quantity, int64_t discount) {
    auto unit = percent(price,int64_t(100U-std::uint64_t(discount)));
    return int64_t(std::uint64_t(unit)*std::uint64_t(quantity));
}
ShopOffer Shop::offer(const ShopTab& tab, const ShopListing& row, Funds funds, int64_t duration) const {
    ShopOffer entry;
    entry.currency = tab.currency;
    entry.listing = row;
    entry.source.item.id = row.item;
    entry.duration_ms = duration;
    entry.discount = tab.percent > 0;
    if (items.contains(row.item)) {
        auto& item = items.at(row.item);
        entry.exists = true;
        entry.original = item.price;
        entry.name = item.item.record.name;
    }
    entry.price = tab.currency == 2 || tab.currency == 3 ? row.price :
                  entry.discount ? percent(entry.original,tab.percent) : entry.original;
    entry.update_funds(funds);
    return entry;
}
BagItem Shop::preview(const ShopListing& row, bool token) const {
    BagItem source;
    source.item = {-1,row.item,-1,0,0,1,row.binding,-1};
    source.series = row.series;
    source.strong = 100;
    if (token || row.minutes > 0) source.expires = datetime(local_unix_seconds+int64_t(row.minutes)*60);
    return source;
}
ShopView Shop::view(const ShopTab& tab, bool open, Funds funds, bool npc) const {
    ShopView result{open,tab.name,tab.id,tab.currency,{},stock(tab.returns,true)};
    bool timed = npc && tab.expires_ms;
    for (auto row : tab.rows) {
        if (timed) row.limit = 3;
        auto entry = offer(tab,row,funds,timed ? tab.expires_ms-local_ms : 0);
        auto payment = items.find(row.payment);
        if (npc) {
            if (!entry.exists) continue;
            entry.source = preview(row);
            bool monetary = tab.currency >= 0 && tab.currency <= 3;
            entry.unit_text = monetary ? Tasks::money(entry.price) : std::to_string(entry.price);
            entry.old_text = monetary ? Tasks::money(entry.original) : std::to_string(entry.original);
            if (row.limit != -1 && row.limit != 3) entry.source.item.count = std::min<int64_t>(1,row.remaining);
            if (payment != items.end() && row.payment > 0) entry.exchange = payment->second.item.record.name;
        }
        result.offers.push_back(std::move(entry));
    }
    return result;
}
StallEntries Shop::stock(BagRows goods, bool recover) const {
    Stock inventory;
    if (!recover) {
        BagCatalog definitions;
        for (auto& row : goods)
            if (items.contains(row.item.id)) definitions.try_emplace(row.item.id,items.at(row.item.id).item.record);
        inventory = BagGrid::rows(goods,definitions);
        goods = inventory;
    }
    StallEntries rows;
    for (auto& row : goods) {
        auto found = items.find(row.item.id);
        if (found == items.end()) continue;
        auto& item = found->second;
        auto& entry = rows.emplace_back();
        entry.source = row;
        entry.id = row.item.db;
        entry.name = item.item.record.name;
        entry.price = std::max<int64_t>(1,item.price);
        entry.allowed = recover || item.can_sell(row.item.forge);
    }
    return rows;
}
ShopCounter Shop::counter(ItemId owner, const ItemGrid& bag, bool reload, const ShopTab* tab, bool open) const {
    ShopCounter result;
    result.bag = bag;
    result.bag.actions = false;
    result.reload = reload;
    for (auto& [slot,row] : bag.slots) {
        auto& p = row.item;
        if (items.contains(p.id) && items.at(p.id).can_sell(p.forge))
            result.sell[p.db] = {owner,p.id,p.index,p.count,p.binding,p.forge};
    }
    if (!tab) return result;
    if (open)
        for (auto& listing : tab->rows)
            if (items.contains(listing.item)) result.cards[listing.id] = preview(listing);
    std::map<ItemId,std::size_t> slots;
    for (auto& entry : stock(tab->returns,true)) {
        auto [it,added] = slots.try_emplace(entry.id,result.buyback.size());
        if (added) result.buyback.emplace_back();
        result.buyback[it->second] = {entry.source,Tasks::money(entry.price)+
                                     (entry.source.item.binding == 1 ? " bạc khóa" : " bạc")};
    }
    return result;
}
ShopCatalog Shop::catalog(const Groups& tabs, std::span<const ShopProduct> products, Funds funds, BagRows goods) const {
    ShopCatalog result;
    result.funds.assign(funds.begin(),funds.end());
    for (std::size_t i = 0; i < tabs.size(); ++i) {
        for (auto& tab : tabs[i]) {
            auto& group = result.groups[i].emplace_back(view(tab,true,funds,false));
            for (auto& entry : group.offers) {
                auto& row = entry.listing;
                entry.source = preview(row,true);
                entry.source.item.binding = tab.currency == 2 ? 0 : 1;
                entry.unbound = tab.currency == 2 && (!entry.exists || !items.at(row.item).item.record.equipment);
                if (entry.exists) entry.icon = items.at(row.item).item.record.icon;
                if (items.contains(row.payment)) {
                    auto& payment = items.at(row.payment).item.record;
                    entry.exchange = payment.name;
                    entry.exchange_icon = payment.icon;
                }
                entry.old_text = Tasks::money(entry.original);
            }
        }
    }
    for (auto& product : products)
        result.products.emplace_back(product).amount = Tasks::number(product.price)+" đ";
    replace_coupons(result,goods);
    return result;
}
void ShopCatalog::balance(std::span<const int64_t> updated) {
    funds = std::vector<int64_t>(updated.begin(),updated.end());
    for (auto& group : groups)
        for (auto& tab : group)
            for (auto& row : tab.offers) row.update_funds(funds);
}
void Shop::replace_coupons(ShopCatalog& data, BagRows goods) const {
    data.coupons.clear();
    for (auto& row : goods) {
        auto found = items.find(row.item.id);
        if (found == items.end()) continue;
        auto& item = found->second;
        if (item.particular >= 1550 && item.particular <= 1554)
            data.coupons.push_back({row,item.item.record.name,item.item.record.icon,item.coupon_value});
    }
    for (auto& group : data.groups)
        for (auto& tab : group)
            for (auto& row : tab.offers) {
                row.prices = {{-1,row.price}};
                row.display_prices = {{-1,Tasks::money(row.price)}};
                for (auto& coupon : data.coupons) {
                    auto id = coupon.source.item.db;
                    auto price = cost(row.price,1,coupon.discount);
                    row.prices[id] = price;
                    row.display_prices[id] = Tasks::money(price);
                }
            }
}
StallDisplay Shop::stall(StallDisplay::Mode mode, ItemId vendor, std::string title, const std::string& fallback,
                         BagRows listings, const std::map<ItemId,int64_t>& prices, BagRows goods, const Rating* rating) const {
    StallDisplay result{mode,vendor,title.empty() ? fallback : title,{},{}};
    if (mode == StallDisplay::name) return result;
    if (!prices.empty()) {
        auto rows = stock(listings,true);
        result.listed = StallItems::listings(rows,prices);
    }
    if (mode == StallDisplay::sell) result.items = stock(goods,false);
    if (rating) {
        ItemSpecs records;
        for (auto rows : {&result.items,&result.listed}) {
            for (auto& row : *rows)
                records.try_emplace(row.source.item.id,items.at(row.source.item.id).item);
            *rows = StallItems::decorate(*rows,records,*rating);
        }
    }
    return result;
}
StallApproach Shop::approach(Position hero, Position seller, const Navigation& terrain) {
    if ((hero-seller).length() <= 50) return {true};
    auto destination = gameplay::approach(hero,seller);
    auto point = destination ? Position::from(*destination) : seller;
    if (!terrain.walkable(point)) point = seller;
    if (!terrain.walkable(point)) return {false,{},"Vị trí này không đến được!"};
    return {false,point};
}
} // namespace ktmcore::gameplay
