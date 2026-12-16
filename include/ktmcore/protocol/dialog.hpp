#pragma once

#include <ktmcore/serialization/message.hpp>
#include <set>

namespace ktmcore::protocol {
struct ItemIdentity {
    std::int64_t id, db;
    bool operator==(const ItemIdentity&) const = default;
};
struct DialogIdentity {
    std::int64_t id, npc;
    std::optional<ItemIdentity> item;
    bool operator==(const DialogIdentity&) const = default;
};
struct DialogInput {
    DialogIdentity identity;
    std::set<std::int64_t> choices;
    serialization::List rewards;
    bool selectable;
    serialization::Value params;
};
enum class DialogUpdate { none, open, close };

class Dialog {
public:
    void open(DialogInput input);
    void close();
    void reset();
    [[nodiscard]] DialogUpdate take();
    [[nodiscard]] bool selectable() const { return current_ && current_->selectable; }
    [[nodiscard]] std::optional<serialization::Object> reply(
        const DialogIdentity& identity, std::optional<std::int64_t> choice, std::int64_t index) const;
private:
    std::optional<DialogInput> current_;
    DialogUpdate update_ = DialogUpdate::none;
};
} // namespace ktmcore::protocol
