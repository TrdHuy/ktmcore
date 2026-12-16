#pragma once

#include <ktmcore/serialization/message.hpp>
#include <cstdint>
#include <optional>
#include <string>

namespace ktmcore::protocol {
struct Item {
    std::int64_t db, id, slot, forge, site, count, binding, index;
};
struct Worn {
    std::int64_t role, slot, site;
};
struct ItemCheck {
    std::int64_t db, id, count, binding, index;
    std::optional<Worn> worn;
    std::optional<std::int64_t> position;
};
enum class Action { equip, unequip, discard, split };

// Pass the first matching inventory entry and a full snapshot comparison,
// including unknown attributes retained by the host.
[[nodiscard]] std::string sale(std::int64_t role, std::int64_t owner, std::int64_t actor,
                              std::int64_t db, Item item, bool same_snapshot);
[[nodiscard]] bool current(std::int64_t actor, Item item, ItemCheck expected);
[[nodiscard]] std::string modify(std::int64_t role, std::int64_t actor, Item item, ItemCheck expected,
                                Action action, bool confirmed, std::int64_t amount = 0);

struct Art {
    std::int64_t slot, item, forge, series;
};
struct Appearance {
    bool local;
    std::int64_t slot;
    std::optional<Art> art;
    int index;
    bool weapon;
};
[[nodiscard]] std::optional<Appearance> appearance(std::int64_t local, std::int64_t id,
                                                   std::int64_t slot, std::optional<Art> art);

[[nodiscard]] serialization::Object property_delta(const serialization::Object& update);
[[nodiscard]] serialization::Object submission(bool gear, serialization::Value item,
                                              serialization::Value rows, serialization::Value tag);

struct WindowRule {
    std::string name;
    bool closable;
    std::size_t minimum_args;
};
[[nodiscard]] bool accepts_window(std::span<const WindowRule> rules, std::string_view name,
                                  std::size_t count, bool close = false);
} // namespace ktmcore::protocol
