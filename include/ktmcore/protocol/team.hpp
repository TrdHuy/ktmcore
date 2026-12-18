#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ktmcore::protocol {
struct Person {
    std::int64_t id = 0;
    std::string name;
    std::int64_t level = 0, map = 0, x = 0, y = 0, hp = 0, max_hp = 0;
    std::int64_t portrait = 0, faction = 0, sex = 0, forge = 0, series = 0;
    std::array<std::int64_t,4> outfit{};
};
struct Invitation {
    std::int64_t team, sender;
    std::string name;
    std::uint64_t serial;
};
struct PeerChange {
    std::int64_t id, team, leader;
};
enum class TeamText { invite, create, decline, promote, leave, peer };
enum class TeamTip { none, created, refused, rejected, promoted, promoted_other, left,
                     requested, joined, full, expelled, expelled_other, left_other, joined_other };
struct Roster {
    std::vector<Person> rows;
    [[nodiscard]] bool contains(std::int64_t id) const;
    [[nodiscard]] auto size() const { return rows.size(); }
    Person& operator[](std::int64_t id);
    void clear() { rows.clear(); }
    void erase(std::int64_t id);
};
struct TeamSnapshot {
    std::int64_t id, leader;
    Roster members, applicants;
    std::optional<Roster> listing;
    std::optional<Invitation> invitation;
    TeamTip tip;
    std::string name;
    bool show;
};

class Team {
public:
    void clear();
    void bind(std::int64_t team,std::int64_t leader) { id_=team; leader_=leader; changed_=true; }
    void local(const Person& person) { members_[person.id]=person; }
    [[nodiscard]] std::int64_t id() const { return id_; }
    [[nodiscard]] std::uint64_t serial() const { return serial_; }
    void dismiss();
    std::optional<PeerChange> text(TeamText action, std::string_view payload, std::int64_t me);
    void load(std::int64_t id, std::int64_t leader, const std::vector<Person>& members,
              bool panel, std::int64_t me);
    void apply(const Person& member, int status, bool kick, std::int64_t me);
    void attributes(const std::vector<std::array<std::int64_t,8>>& changes);
    void applicant(const Person& person);
    [[nodiscard]] std::optional<Invitation> take_invite(std::int64_t sender, std::uint64_t serial);
    [[nodiscard]] std::optional<TeamSnapshot> snapshot();
    [[nodiscard]] const Roster& members() const { return members_; }
    [[nodiscard]] std::int64_t leader() const { return leader_; }
private:
    void reset_group();
    void notify(TeamTip tip, std::string name = {});
    std::int64_t id_ = -1, leader_ = -1;
    Roster members_, applicants_;
    std::optional<Roster> listing_;
    std::vector<Invitation> invitations_;
    std::uint64_t serial_ = 0;
    bool changed_ = false, panel_ = false, show_ = false;
    TeamTip tip_ = TeamTip::none;
    std::string name_;
};
} // namespace ktmcore::protocol
