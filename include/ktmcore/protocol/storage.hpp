#pragma once

#include <ktmcore/protocol/inventory.hpp>
#include <array>

namespace ktmcore::protocol {
struct StorageKey { std::int64_t owner, site, db, index, id, count; };
struct StorageMoney { std::string body; int error = 0; };
struct StorageDelta {
    Item item;
    std::int64_t increase;
    std::optional<std::int64_t> slot;
    int notice;
};
struct StorageAddition {
    serialization::Object row;
    std::int64_t amount;
};
[[nodiscard]] StorageMoney storage_money(std::int64_t role, std::int64_t amount,
                                         std::int64_t carried, std::int64_t stored);
[[nodiscard]] bool storage_item(Item item, std::int64_t role, std::int64_t actor, int site,
                               std::int64_t db, bool worn, std::optional<StorageKey> key);
[[nodiscard]] std::string transfer(std::int64_t role, Item item);
[[nodiscard]] std::optional<StorageDelta> storage_delta(Item item, std::array<std::int32_t,8> fields);
[[nodiscard]] std::optional<StorageAddition> storage_add(
    const serialization::Object& event, std::int64_t role, int site, bool exists);
[[nodiscard]] std::optional<std::int64_t> storage_value(std::string_view text);
} // namespace ktmcore::protocol
