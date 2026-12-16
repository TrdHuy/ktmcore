#pragma once
#include <ktmcore/network/services.hpp>
#include <ktmcore/session/access.hpp>
namespace ktmcore::session {
[[nodiscard]] std::pair<std::string,std::string> device_fields(std::string_view platform,std::string model);
[[nodiscard]] serialization::Bytes visit_packet(std::int64_t stamp,int server,std::string user,std::string digest);
enum class AccountAction { cancel,registration,recover,email,replace };
struct AccountValues {
    std::string user,password,email,phone,answer;
};
struct AccountResponse {
    std::optional<Account> account;
    bool network=false;
};
struct AccountPost {
    std::uint64_t revision;
    std::optional<network::Query> query={};
    AccountResponse immediate={};
};
// The host posts the form once and never logs it. Only the opaque recovery
// ticket is kept between responses, and is removed from the UI-facing result.
class AccountRequests {
    std::uint64_t generation=0;
    AccountAction pending=AccountAction::cancel;
    std::optional<std::string> ticket;
public:
    [[nodiscard]] bool pending_ticket() const {return ticket.has_value();}
    [[nodiscard]] AccountPost prepare(AccountAction,const AccountValues&);
    [[nodiscard]] AccountResponse complete(std::uint64_t revision,const serialization::Object&,bool unavailable);
};
} // namespace ktmcore::session
