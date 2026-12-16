#include <ktmcore/protocol/social.hpp>
#include "fields.hpp"
#include "../text.hpp"
#include <algorithm>

namespace ktmcore::protocol {
using serialization::Object;
using std::int64_t;
using std::to_string;

namespace {
int64_t value(const Object& row, int tag) {
    const auto n = detail::number(row,tag);
    return n ? *n : 0;
}

std::string name(const Object& row) {
    auto field = detail::field(row,3);
    if (field) if (auto text = std::get_if<std::string>(&field->data)) return *text;
    return {};
}

void replace(std::vector<Object>& rows, Object entry) {
    const auto db = value(entry,1);
    for (auto& row : rows) {
        if (value(row,1) != db) continue;
        row = std::move(entry);
        return;
    }
    rows.push_back(std::move(entry));
}
} // namespace

std::optional<std::string> contact_request(ContactAction action, int64_t local, int64_t other,
                                           int64_t db, std::string_view text, int kind) {
    switch (action) {
    case ContactAction::list: return to_string(local);
    case ContactAction::add:
        if (text.empty() || text.find(':') != std::string_view::npos || kind < 0 || kind > 2) return {};
        return "-1:" + to_string(other) + ":" + std::string(text) + ":" + to_string(kind);
    case ContactAction::remove: return to_string(db) + ":" + to_string(local);
    case ContactAction::ask:
    case ContactAction::reject: return to_string(other);
    }
    return {};
}

void Contacts::load(std::vector<Object> rows) {
    contacts_.clear();
    std::map<int64_t,std::size_t> positions;
    for (auto& row : rows) {
        auto [pos,first] = positions.emplace(value(row,1),contacts_.size());
        if (first) contacts_.push_back(std::move(row));
        else contacts_[pos->second] = std::move(row);
    }
    open_ = changed_ = true;
}

ContactMessage Contacts::add(Object row) {
    const auto db = detail::number(row,1);
    if (!db) return {};
    const auto group = static_cast<int>(std::clamp<int64_t>(value(row,10),0,2));
    if (*db == -10000) return {ContactNotice::missing,{},group};
    if (*db == -10001) return {ContactNotice::full,{},group};
    if (*db < 0) return {};
    auto title = name(row);
    const auto id = value(row,2);
    std::erase_if(requests_,[id](const auto& request) { return value(request,2) == id; });
    replace(contacts_,std::move(row));
    changed_ = true;
    return {ContactNotice::added,std::move(title),group};
}

ContactMessage Contacts::invite(Object row) {
    const auto id = detail::number(row,2);
    if (!id) return {};
    auto title = name(row);
    if (std::none_of(requests_.begin(),requests_.end(),[id](const auto& request) { return value(request,2) == *id; })) {
        requests_.push_back(std::move(row));
        changed_ = true;
    }
    return {ContactNotice::invited,std::move(title)};
}

ContactMessage Contacts::remove(std::string_view body) {
    auto fields = split_fields(body);
    const auto db = parse_integer(fields.front());
    if (fields.size() != 3 || !db) return {};
    std::erase_if(contacts_,[db](const auto& row) { return value(row,1) == *db; });
    changed_ = true;
    return {ContactNotice::removed,std::string(fields[1])};
}

ContactMessage Contacts::decline(std::string_view body, int64_t local) {
    auto fields = split_fields(body);
    const auto actor = parse_integer(fields.front());
    if (fields.size() != 2 || !actor) return {};
    if (*actor != local) return {ContactNotice::declined,std::string(fields[1])};
    if (auto id = parse_integer(fields[1])) {
        std::erase_if(requests_,[id](const auto& row) { return value(row,2) == *id; });
        changed_ = true;
    }
    return {};
}

std::optional<ContactSnapshot> Contacts::snapshot() {
    if (!changed_) return {};
    const bool open = open_;
    open_ = changed_ = false;
    return ContactSnapshot{open,contacts_,requests_};
}

std::string team_request(TeamOp operation, int64_t other, int64_t team) {
    switch (operation) {
    case TeamOp::create: case TeamOp::info: case TeamOp::leave: return {};
    case TeamOp::accept: return "-1|" + to_string(team);
    case TeamOp::approve: return to_string(other) + "|" + to_string(team);
    case TeamOp::decline: return to_string(other) + "|-1|0";
    case TeamOp::reject: return "-1|" + to_string(other) + "|1";
    default: return to_string(other);
    }
}
} // namespace ktmcore::protocol
