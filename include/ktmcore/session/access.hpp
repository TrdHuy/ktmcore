#pragma once
#include <ktmcore/serialization/message.hpp>

namespace ktmcore::session {
enum class AccountKind { login, reply, registration, change };
struct Account {
    std::int32_t code=0,role=0,expiry=0;
    std::int64_t stamp=0;
    std::optional<std::string> message,ticket,captcha;
    std::string access,last_time,last_ip,uid,user,mode="1";
};
[[nodiscard]] std::optional<Account> decode_account(AccountKind,const serialization::Object&);

enum class AccessError { none, connection, failed, message, maintenance, credentials, expired,
                         invalid, locked, wait, interrupted, old_client, unreachable };
struct LoginReply {
    AccessError error;
    std::string message,access;
};
struct Identity {
    std::string uid,user,mode,ticket;
    std::int64_t stamp;
};
struct Verification {
    AccessError error;
    std::int64_t wait=0;
    std::optional<Identity> identity={};
};
struct SessionTicket {
    std::string user,ticket,adult;
};
struct TicketReply {
    AccessError error;
    std::optional<SessionTicket> identity={};
};

[[nodiscard]] LoginReply login(const serialization::Object&,bool unavailable);
[[nodiscard]] Verification verify(const serialization::Object&);
[[nodiscard]] TicketReply ticket(const std::vector<std::string>& fields,std::string_view expected);
[[nodiscard]] std::string game_request(const std::string& uid,const SessionTicket& state,
    std::int64_t nonce,std::int64_t protocol,const std::string& client,const std::string& suffix);
} // namespace ktmcore::session
