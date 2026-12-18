#pragma once

#include <ktmcore/serialization/message.hpp>

namespace ktmcore::protocol {
enum class ContactAction { list, add, remove, ask, reject };
enum class ContactNotice { none, added, missing, full, removed, declined, invited };
struct ContactMessage {
    ContactNotice type = ContactNotice::none;
    std::string name;
    int group = 0;
};
struct ContactSnapshot {
    bool open;
    std::vector<serialization::Object> contacts, requests;
};
[[nodiscard]] std::optional<std::string> contact_request(
    ContactAction action, std::int64_t local, std::int64_t other, std::int64_t db,
    std::string_view name, int kind);

class Contacts {
public:
    void load(std::vector<serialization::Object> rows);
    ContactMessage add(serialization::Object row);
    ContactMessage invite(serialization::Object row);
    ContactMessage remove(std::string_view body);
    ContactMessage decline(std::string_view body, std::int64_t local);
    [[nodiscard]] std::optional<ContactSnapshot> snapshot();
private:
    bool open_ = false, changed_ = false;
    std::vector<serialization::Object> contacts_, requests_;
};

enum class TeamOp { create, info, invite, request, accept, approve, decline, reject, kick, promote, leave };
[[nodiscard]] std::string team_request(TeamOp operation, std::int64_t other, std::int64_t team);
} // namespace ktmcore::protocol
