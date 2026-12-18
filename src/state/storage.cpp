#include <ktmcore/state/storage.hpp>
#include "../protocol/fields.hpp"
#include <algorithm>

namespace ktmcore::state {
using namespace serialization;
using namespace protocol::detail;
namespace {
bool valid(int site) { return site == 0 || site == 1; }
auto locate(Storage::Rows& rows, std::int64_t db) {
    return std::find_if(rows.begin(),rows.end(),[db](const Object& row) {
        const auto id = number(row,1);
        return id && *id == db;
    });
}
} // namespace

bool Storage::update_bag(std::int64_t db,Object properties) {
    auto row=locate(sites_[0],db);
    if (row==sites_[0].end()) return false;
    for (auto& [tag,value]:properties) if (tag!=1) write(*row,tag,std::move(value));
    return true;
}

bool Storage::move_to_warehouse(std::int64_t db) {
    auto& bag=sites_[0];
    auto it=locate(bag,db);
    if (it==bag.end()) return false;
    auto site=number(*it,7),count=number(*it,9);
    if (!site || *site!=1 || !count || *count<=0) return false;
    sites_[1].push_back(std::move(*it));
    bag.erase(it);
    return true;
}

std::optional<std::pair<int,Object>> Storage::remove(std::int64_t db) {
    for (int site : {0,1}) {
        auto& rows=sites_[site];
        auto it=locate(rows,db);
        if (it==rows.end()) continue;
        auto row=std::move(*it);
        rows.erase(it);
        write(row,9,Value{std::int64_t{0}});
        return {{site,std::move(row)}};
    }
    return {};
}

bool Storage::replace(int site, Rows rows) {
    if (!valid(site)) return false;
    sites_[site] = std::move(rows);
    return true;
}

std::span<const Object> Storage::rows(int site) const {
    if (!valid(site)) return {};
    return sites_[site];
}

bool Storage::load(int site, std::span<const std::uint8_t> packet, const Schema& schema,
                   std::string_view layout) {
    if (!valid(site)) return false;
    const auto data = decode_message(schema,layout,packet);
    if (!data) return false;
    const auto entries = field(*data,1);
    if (!entries || !std::holds_alternative<List>(entries->data)) return false;
    Rows rows;
    for (const auto& entry : std::get<List>(entries->data)) {
        if (!std::holds_alternative<Object>(entry.data)) return false;
        rows.push_back(std::get<Object>(entry.data));
    }
    return replace(site,std::move(rows));
}

std::optional<StorageEvent> Storage::add(const Object& entry, std::int64_t actor, int site) {
    auto db = number(entry,2);
    if (!valid(site) || !db) return {};
    auto& rows = sites_[site];
    auto result = protocol::storage_add(entry,actor,site,locate(rows,*db) != rows.end());
    if (!result) return {};
    rows.push_back(result->row);
    return StorageEvent{std::move(result->row),result->amount,{},0};
}

std::optional<StorageEvent> Storage::change(int site, std::span<const std::uint8_t> packet) {
    if (!valid(site)) return {};
    auto parsed = decode_direct(packet,8);
    if (!parsed) return {};
    std::array<std::int32_t,8> fields;
    std::copy_n(parsed->begin(),fields.size(),fields.begin());
    auto& rows = sites_[site];
    auto it = locate(rows,fields[2]);
    if (it == rows.end()) return {};
    for (int tag : {1,2,3,4,7,9,10,11}) if (!number(*it,tag)) return {};
    const auto value = [&](int tag) { return *number(*it,tag); };
    auto delta = protocol::storage_delta({value(1),value(2),value(3),value(4),value(7),
                                           value(9),value(10),value(11)},fields);
    if (!delta) return {};
    const auto& item = delta->item;
    write(*it,3,Value{item.slot});
    write(*it,7,Value{item.site});
    write(*it,9,Value{item.count});
    write(*it,10,Value{item.binding});
    write(*it,11,Value{item.index});
    StorageEvent result{*it,site ? 0 : delta->increase,site ? std::nullopt : delta->slot,site ? 0 : delta->notice};
    if (!item.count) rows.erase(it);
    else if (site == 1 && item.site == 0) {
        sites_[0].push_back(std::move(*it));
        rows.erase(it);
    }
    return result;
}
} // namespace ktmcore::state
