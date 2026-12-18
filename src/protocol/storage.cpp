#include <ktmcore/protocol/storage.hpp>
#include "fields.hpp"
#include "../text.hpp"
#include <algorithm>

namespace ktmcore::protocol {
using std::int64_t;
using std::to_string;

StorageMoney storage_money(int64_t role, int64_t amount, int64_t carried, int64_t stored) {
    if (amount == 0) return {};
    if (amount > 0 && amount > carried) return {{},-1};
    if (amount < 0 && (stored < 0 || amount < -stored)) return {{},-2};
    return {to_string(role) + ":" + to_string(amount)};
}

bool storage_item(Item item, int64_t role, int64_t actor, int site, int64_t db, bool worn,
                  std::optional<StorageKey> key) {
    if (item.db != db || item.site != site || item.count <= 0 || (item.slot >= 0) != worn) return false;
    return !key || (key->owner == role && actor == role && key->site == site && key->db == db &&
                    key->index == item.index && key->id == item.id && key->count == item.count);
}

std::string transfer(int64_t role, Item item) {
    if (item.site < 0 || item.site > 1) return {};
    return to_string(role) + ":3:" + to_string(item.db) + ":" + to_string(item.id) + ":-1:" +
           to_string(1 - item.site) + ":" + to_string(item.count) + ":-1:";
}

StorageRefusal storage_refusal(std::int32_t state) {
    if (state == -1000) return StorageRefusal::unequip_full;
    if (state == -3) return StorageRefusal::bag_full;
    return StorageRefusal::none;
}

std::optional<StorageDelta> storage_delta(Item item, std::array<std::int32_t,8> fields) {
    if (fields[0] < 0 || fields[2] != item.db) return {};
    const auto slot = item.slot, count = item.count;
    if (fields[5] > 0) {
        item.slot = fields[3];
        item.site = fields[4];
        item.count = fields[5];
        item.index = fields[6];
    } else item.count = 0;
    StorageDelta delta{item,0,{},0};
    switch (fields[1]) {
    case 0: case 3: case 4: case 5:
        if (fields[7] > 0 && item.count > count && count >= INT32_MIN) delta.increase = item.count - count;
        break;
    case 1:
        delta.item.binding = 1;
        delta.slot = fields[3];
        delta.notice = 1;
        break;
    case 2:
        delta.slot = slot;
        delta.notice = 2;
        break;
    }
    return delta;
}

std::optional<StorageAddition> storage_add(const serialization::Object& event, int64_t role, int site, bool exists) {
    using namespace serialization;
    auto actor = detail::number(event,1), id = detail::number(event,2), target = detail::number(event,7);
    auto count = detail::number(event,5), notify = detail::number(event,8);
    if (exists || !actor || *actor != role || !id || *id < 0 || !target || *target != site || !count || !notify)
        return {};
    const auto date = detail::field(event,9);
    std::string until;
    if (date && std::holds_alternative<std::string>(date->data)) until = std::get<std::string>(date->data);
    std::replace(until.begin(),until.end(),'$',':');
    Object row;
    constexpr int source[] = {2,3,13,4,0,0,7,14,5,6,11,10,15,12};
    for (int tag = 1; tag <= 14; ++tag) {
        if (tag == 5) row.emplace_back(tag,Value{std::string{"1900-01-01 12:00:00"}});
        else if (tag == 6) row.emplace_back(tag,Value{until});
        else if (auto value = detail::field(event,source[tag-1])) row.emplace_back(tag,*value);
        else return {};
    }
    return StorageAddition{std::move(row),*notify > 0 ? *count : 0};
}

std::optional<int64_t> storage_value(std::string_view text) {
    const auto fields = split_fields(text);
    if (fields.size() != 2 || !parse_integer(fields[0])) return {};
    return parse_integer(fields[1]);
}
} // namespace ktmcore::protocol
