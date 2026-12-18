#include <ktmcore/protocol/family.hpp>
#include "fields.hpp"
#include "../text.hpp"
#include <algorithm>
#include <utility>

namespace ktmcore::protocol {
using namespace serialization;
using std::int64_t;
using std::to_string;

namespace {
int64_t field_number(const Object& row, int tag) {
    auto value = detail::number(row,tag);
    return value ? *value : 0;
}

void normalize(Object& row, std::initializer_list<int> fields) {
    for (auto tag : fields) {
        const auto value = detail::field(row,tag);
        if (!value || std::holds_alternative<std::monostate>(value->data))
            detail::write(row,tag,Value{std::string{}});
    }
}

std::vector<Object> take_rows(Object& row, int tag) {
    std::vector<Object> result;
    if (auto field = detail::field(row,tag)) {
        if (auto list = std::get_if<List>(&field->data))
            for (const auto& value : *list)
                if (auto member = std::get_if<Object>(&value.data)) result.push_back(*member);
    }
    std::erase_if(row,[tag](const auto& pair) { return pair.first == tag; });
    return result;
}
} // namespace

void Family::clear() { *this = Family{}; }
void Family::created() { pending_ = FamilyView{}; }
std::optional<FamilyView> Family::snapshot() { return std::exchange(pending_,std::nullopt); }

void Family::list(std::vector<Object> rows) {
    if (listing_) return;
    listing_ = true;
    sizes_.clear();
    for (auto& row : rows) {
        normalize(row,{2,3,5,8});
        sizes_[field_number(row,1)] = field_number(row,7);
    }
    pending_.emplace();
    pending_->mode = FamilyView::Mode::list;
    pending_->choices = std::move(rows);
}

void Family::load(Object data) {
    if (!roster_.data.empty() || !detail::number(data,1)) return;
    normalize(data,{2,5,6});
    roster_.mode = FamilyView::Mode::roster;
    roster_.members = take_rows(data,7);
    roster_.applicants = take_rows(data,9);
    roster_.data = std::move(data);
    pending_ = roster_;
}

void Family::notice(Value text) {
    if (roster_.data.empty()) return;
    detail::write(roster_.data,5,std::move(text));
    roster_.update = FamilyUpdate::notice;
    pending_ = roster_;
}

bool Family::update(FamilyUpdate action, std::string_view text) {
    if (roster_.data.empty()) return false;
    const auto parts = split_fields(text);
    if (parts.size() < 2) return false;
    const auto result = parse_integer(parts[0]), id = parse_integer(parts[1]);
    if (!result || !id) return false;
    auto& members = roster_.members;
    if (action == FamilyUpdate::kick) {
        if (*result <= 0 || parts.size() != 2) return false;
        std::erase_if(members,[&](const Object& row) { return field_number(row,1) == *id; });
    } else if (action == FamilyUpdate::rank) {
        for (auto& row : members) {
            if (field_number(row,1) != *result) continue;
            detail::write(row,4,Value{*id});
            break;
        }
    } else if (action == FamilyUpdate::application) {
        if (*result <= 0) return false;
        if (*result == 200) {
            if (parts.size() < 8) return false;
            Object member{{1,Value{*id}},{2,Value{std::string(parts[2])}}};
            for (int i = 3; i < 8; ++i) {
                const auto n = parse_integer(parts[i]);
                if (!n) return false;
                member.emplace_back(i,Value{*n});
            }
            auto it = std::find_if(members.begin(),members.end(),
                                   [&](const Object& row) { return field_number(row,1) == *id; });
            if (it == members.end()) members.push_back(std::move(member));
            else *it = std::move(member);
        }
        std::erase_if(roster_.applicants,[&](const Object& row) { return field_number(row,2) == *id; });
    } else return false;
    roster_.update = action;
    pending_ = roster_;
    return true;
}

FamilyJoin Family::join(int64_t role, int64_t member, int64_t family) const {
    if (!sizes_.contains(family)) return {{},FamilyJoin::Error::missing};
    if (member > 0) return {{},FamilyJoin::Error::already_member};
    if (sizes_.at(family) >= 30) return {{},FamilyJoin::Error::full};
    return {to_string(role)+":"+to_string(family)};
}

std::optional<std::string> Family::manage(FamilyActor actor, FamilyOp action, int64_t id,
                                           int64_t rank, bool confirmed) const {
    if (!confirmed || roster_.data.empty() || field_number(roster_.data,1) != actor.family) return {};
    if (action == FamilyOp::quit) {
        if (actor.rank == 1 || roster_.members.empty()) return {};
        return to_string(actor.role)+":"+to_string(actor.family);
    }
    if (actor.rank != 1 && actor.rank != 2) return {};
    if (action == FamilyOp::admit || action == FamilyOp::deny) {
        for (const auto& row : roster_.applicants)
            if (field_number(row,2) == id)
                return to_string(id)+(action == FamilyOp::admit ? ":1:" : ":0:")+to_string(actor.family);
        return {};
    }
    for (const auto& row : roster_.members) {
        if (field_number(row,1) != id || id == actor.role || (actor.rank != 2 && field_number(row,4) == 1)) continue;
        if (action == FamilyOp::kick) return to_string(id)+":"+to_string(actor.family);
        if (rank == 0 || (actor.rank == 1 && (rank == 1 || rank == 2))) return to_string(id)+":"+to_string(rank);
    }
    return {};
}

std::optional<Object> Family::edit(FamilyActor actor, std::string title, bool confirmed) const {
    if (!confirmed || title.empty() || roster_.data.empty() || field_number(roster_.data,1) != actor.family ||
        (actor.rank != 1 && actor.rank != 2)) return {};
    return Object{{1,Value{actor.family}},{2,Value{std::move(title)}}};
}

std::optional<std::string> Family::create(int64_t role, std::string_view title, bool has_word) {
    if (!has_word || title.empty()) return {};
    return to_string(role)+":"+std::string(title);
}

std::optional<std::string> Family::open(int64_t family) {
    if (family <= 0) return {};
    return to_string(family);
}
std::string Family::list_packet(int64_t role) { return to_string(role); }
std::string Family::destroy_packet(int64_t role, int64_t family) { return to_string(role)+":"+to_string(family); }
} // namespace ktmcore::protocol
