#include "fields.hpp"
#include <ktmcore/protocol/mail.hpp>
#include "../text.hpp"
#include <algorithm>

namespace ktmcore::protocol {
using namespace serialization;
using std::int64_t;

using detail::number;
using detail::field;
using detail::write;

std::optional<std::string> Mailbox::request(MailAction action, int64_t role, int64_t id, bool refresh) {
    if (action == MailAction::list) {
        opening_ = !refresh;
        return std::to_string(role);
    }
    auto letter = letters_.find(id);
    if (letter == letters_.end()) return {};
    if (action == MailAction::claim) {
        const auto attachment = number(letter->second,10);
        if (!attachment || *attachment != 1) return {};
    }
    return std::to_string(role) + ":" + std::to_string(id);
}

void Mailbox::load(std::vector<Object> rows) {
    letters_.clear();
    order_.clear();
    for (auto& row : rows) {
        auto id = number(row,1);
        if (!id) continue;
        if (!letters_.contains(*id)) order_.push_back(*id);
        letters_[*id] = std::move(row);
    }
    if (opening_ || !letters_.contains(selected_)) selected_ = 0;
    opening_ = detail_ = false;
    open_ = changed_ = true;
}

bool Mailbox::read(const Object& detail) {
    auto id = number(detail,1);
    if (!id || !letters_.contains(*id)) return false;
    auto& row = letters_.at(*id);
    selected_ = *id;
    write(row,8,Value{int64_t{1}});
    for (auto tag : {12,15}) {
        if (auto value = field(detail,tag)) write(row,tag,*value);
    }
    detail_ = changed_ = true;
    return true;
}

std::optional<int64_t> Mailbox::acknowledge(MailAction action, std::string_view reply) {
    if (action != MailAction::claim && action != MailAction::erase) return {};
    const auto fields = split_fields(reply);
    if (fields.size() != 3) return {};
    const auto first = parse_integer(fields[0]), second = parse_integer(fields[1]), last = parse_integer(fields[2]);
    if (!first || !second || !last) return {};
    const bool claim = action == MailAction::claim;
    const auto status = claim ? *first : *last;
    const auto id = claim ? *last : *second;
    if (claim ? status != 1 : (status == -100 || status == -101)) return status;
    if (!letters_.contains(id)) return {};
    if (claim) {
        selected_ = id;
        auto& row = letters_.at(id);
        for (int tag : {10,13,14}) write(row,tag,Value{int64_t{0}});
        write(row,15,Value{List{}});
    } else {
        letters_.erase(id);
        std::erase(order_,id);
        if (selected_ == id) selected_ = 0;
    }
    detail_ = claim;
    changed_ = true;
    return {};
}

std::optional<MailSnapshot> Mailbox::snapshot() {
    if (!changed_) return {};
    MailSnapshot snapshot{{},selected_,open_,detail_};
    for (auto id : order_) snapshot.letters.push_back(letters_.at(id));
    open_ = changed_ = false;
    return snapshot;
}
} // namespace ktmcore::protocol
