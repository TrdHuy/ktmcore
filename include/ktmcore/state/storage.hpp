#pragma once

#include <ktmcore/protocol/storage.hpp>

namespace ktmcore::state {
struct StorageEvent {
    serialization::Object row;
    std::int64_t amount;
    std::optional<std::int64_t> slot;
    int notice;
};

// Site 0 is the active bag and site 1 the separate warehouse list.
// The host owns the schema and passes the repeated-row wrapper as the layout.
class Storage {
public:
    using Rows = std::vector<serialization::Object>;
    [[nodiscard]] bool load(int site, std::span<const std::uint8_t> packet,
                            const serialization::Schema& schema, std::string_view layout = "items");
    bool update_bag(std::int64_t db,serialization::Object properties);
    bool move_to_warehouse(std::int64_t db);
    // The row leaves the bag, or the warehouse when the bag does not hold it.
    [[nodiscard]] std::optional<std::pair<int,serialization::Object>> remove(std::int64_t db);
    [[nodiscard]] bool replace(int site, Rows rows);
    [[nodiscard]] std::span<const serialization::Object> rows(int site) const;
    [[nodiscard]] std::optional<StorageEvent> add(
        const serialization::Object& entry, std::int64_t actor, int site);
    [[nodiscard]] std::optional<StorageEvent> change(
        int site, std::span<const std::uint8_t> packet);
private:
    std::array<Rows,2> sites_;
};
} // namespace ktmcore::state
