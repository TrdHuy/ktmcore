#include <algorithm>
#include <ktmcore/protocol/team.hpp>
#include "../text.hpp"
#include <utility>

namespace ktmcore::protocol {
using std::int64_t;
constexpr std::size_t limit = 6;

bool Roster::contains(int64_t id) const {
    return std::any_of(rows.begin(),rows.end(),[id](const auto& person) { return person.id == id; });
}

Person& Roster::operator[](int64_t id) {
    for (auto& row : rows) if (row.id == id) return row;
    rows.emplace_back();
    rows.back().id = id;
    return rows.back();
}

void Roster::erase(int64_t id) {
    std::erase_if(rows,[id](const auto& person) { return person.id == id; });
}

void Team::notify(TeamTip tip, std::string name) {
    tip_ = tip;
    name_ = std::move(name);
    changed_ = true;
}

void Team::dismiss() {
    panel_ = show_ = false;
    listing_.reset();
}

void Team::reset_group() {
    listing_.reset();
    id_ = leader_ = -1;
    members_.clear();
    applicants_.clear();
    invitations_.clear();
    notify(TeamTip::none);
}

void Team::clear() {
    dismiss();
    reset_group();
}

std::optional<Invitation> Team::take_invite(int64_t sender, std::uint64_t serial) {
    for (auto it = invitations_.end(); it != invitations_.begin();) {
        --it;
        if (serial && serial != it->serial) continue;
        if (sender != it->sender) return {};
        auto result = *it;
        invitations_.erase(it);
        changed_ = true;
        return result;
    }
    return {};
}

std::optional<PeerChange> Team::text(TeamText action, std::string_view payload, int64_t me) {
    auto parts = split_fields(payload);
    auto first = parse_integer(parts[0]);
    if (!first && action != TeamText::leave) return {};
    switch (action) {
    case TeamText::invite:
        if (*first < 0 || parts.size() != 3 || !parse_integer(parts[1]) || *parse_integer(parts[1]) <= 0) return {};
        invitations_.push_back({*first,*parse_integer(parts[1]),std::string(parts[2]),++serial_});
        break;
    case TeamText::create:
        if (*first < 0 || parts.size() != 1) return {};
        reset_group();
        id_ = *first;
        leader_ = me;
        notify(TeamTip::created);
        break;
    case TeamText::decline: {
        if (parts.size() != 3 || !parse_integer(parts[1]) || !parse_integer(parts[2])) return {};
        const auto other = *parse_integer(parts[1]);
        applicants_.erase(other);
        if (*first == me && parts[2] == "0") notify(TeamTip::refused);
        else if (other == me && parts[2] == "1") notify(TeamTip::rejected);
        break;
    }
    case TeamText::promote:
        if (parts.size() < 2) return {};
        leader_ = *first;
        applicants_.clear();
        notify(leader_ == me ? TeamTip::promoted : TeamTip::promoted_other,std::string(parts[1]));
        break;
    case TeamText::leave: {
        auto waiting = std::move(applicants_);
        reset_group();
        applicants_ = std::move(waiting);
        applicants_.erase(me);
        notify(TeamTip::left);
        break;
    }
    case TeamText::peer:
        if (*first == me || parts.size() != 3 || !parse_integer(parts[1]) || !parse_integer(parts[2])) return {};
        return PeerChange{*first,*parse_integer(parts[1]),*parse_integer(parts[2])};
    }
    changed_ = true;
    return {};
}

void Team::load(int64_t id, int64_t leader, const std::vector<Person>& members, bool panel, int64_t me) {
    if (panel) {
        if (panel_) return;
        panel_ = show_ = true;
        listing_.emplace();
    } else {
        listing_.reset();
        notify(TeamTip::joined);
        id_ = id;
        leader_ = leader;
        invitations_.clear();
        applicants_.erase(me);
    }
    auto& roster = panel ? *listing_ : members_;
    roster.clear();
    for (const auto& person : members) {
        if (roster.size() >= limit) notify(TeamTip::full);
        roster[person.id] = person;
    }
    changed_ = true;
}

void Team::apply(const Person& member, int status, bool kick, int64_t me) {
    if (kick && status != 0) return;
    if (status == 0) {
        if (member.id == me) {
            reset_group();
            notify(kick ? TeamTip::expelled : TeamTip::left);
        } else {
            members_.erase(member.id);
            if (listing_) listing_->erase(member.id);
            notify(kick ? TeamTip::expelled_other : TeamTip::left_other,member.name);
        }
    } else if (status == 1) {
        members_[member.id] = member;
        if (listing_) (*listing_)[member.id] = member;
        applicants_.erase(member.id);
        notify((listing_ ? listing_->size() : members_.size()) > limit ? TeamTip::full : TeamTip::joined_other,member.name);
    }
    changed_ = true;
}

void Team::attributes(const std::vector<std::array<int64_t,8>>& changes) {
    for (const auto& row : changes) {
        for (auto* roster : {&members_,listing_ ? &*listing_ : nullptr}) {
            if (!roster || !roster->contains(row[0])) continue;
            auto& entry = (*roster)[row[0]];
            entry.map = row[1];
            entry.x = row[2];
            entry.y = row[3];
            entry.hp = row[4];
            entry.max_hp = row[5];
            entry.portrait = row[6];
            entry.faction = row[7];
        }
    }
    changed_ = true;
}

void Team::applicant(const Person& person) {
    applicants_[person.id] = person;
    notify(TeamTip::requested,person.name);
}

std::optional<TeamSnapshot> Team::snapshot() {
    if (!changed_) return {};
    std::optional<Invitation> current;
    if (!invitations_.empty()) current = invitations_.back();
    TeamSnapshot state{id_,leader_,members_,applicants_,listing_,current,tip_,name_,show_};
    changed_ = show_ = false;
    tip_ = TeamTip::none;
    name_.clear();
    return state;
}
} // namespace ktmcore::protocol
