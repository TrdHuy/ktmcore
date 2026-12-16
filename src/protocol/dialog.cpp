#include <ktmcore/protocol/dialog.hpp>
#include <utility>

namespace ktmcore::protocol {
void Dialog::open(DialogInput input) {
    if (input.rewards.empty()) input.selectable = false;
    current_ = std::move(input);
    update_ = DialogUpdate::open;
}

void Dialog::close() {
    current_.reset();
    update_ = DialogUpdate::close;
}

void Dialog::reset() {
    current_.reset();
    update_ = DialogUpdate::none;
}

DialogUpdate Dialog::take() { return std::exchange(update_,DialogUpdate::none); }

std::optional<serialization::Object> Dialog::reply(
    const DialogIdentity& identity, std::optional<std::int64_t> choice, std::int64_t index) const {
    if (!current_ || current_->identity != identity) return {};
    using serialization::Value;
    Value selected;
    std::int64_t answer = 0;
    if (current_->selectable) {
        if (index < 0 || static_cast<std::uint64_t>(index) >= current_->rewards.size()) return {};
        selected = current_->rewards[static_cast<std::size_t>(index)];
    } else {
        if (!choice || !current_->choices.contains(*choice)) return {};
        answer = *choice;
    }
    serialization::Object fields{{1,Value{identity.id}}};
    if (identity.item) {
        fields.emplace_back(2,Value{identity.item->id});
        fields.emplace_back(3,Value{identity.item->db});
    } else fields.emplace_back(2,Value{identity.npc});
    const int base = identity.item ? 4 : 3;
    fields.emplace_back(base,Value{answer});
    fields.emplace_back(base+1,std::move(selected));
    fields.emplace_back(base+2,current_->params);
    return fields;
}
} // namespace ktmcore::protocol
