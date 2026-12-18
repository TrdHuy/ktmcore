#include <limits>
#include <ktmcore/session/access.hpp>
#include <ktmcore/protocol/result_codes.hpp>
#include "../protocol/fields.hpp"
#include "../text.hpp"
#include <algorithm>

namespace ktmcore::session {
using namespace serialization;
using protocol::detail::field;
using std::to_string;
namespace {
std::int64_t wait_seconds(std::string_view uid) {
    constexpr std::string_view spaces[]={"\t","\n","\v","\f","\r"," ","\u0085","\u00a0","\u1680",
        "\u2000","\u2001","\u2002","\u2003","\u2004","\u2005","\u2006","\u2007","\u2008",
        "\u2009","\u200a","\u2028","\u2029","\u202f","\u205f","\u3000"};
    auto parts=split_fields(uid);
    if (parts.size()<2) return 0;
    auto s=parts[1];
    for (;;) {
        auto size=s.size();
        for (auto space:spaces) {
            if (s.starts_with(space)) s.remove_prefix(space.size());
            if (s.ends_with(space)) s.remove_suffix(space.size());
        }
        if (s.size()==size) {
            // The client reads the wait with int.TryParse: outside Int32 it shows 0.
            auto seconds=parse_integer(s).value_or(0);
            return seconds<std::numeric_limits<std::int32_t>::min() ||
                   seconds>std::numeric_limits<std::int32_t>::max() ? 0 : seconds;
        }
    }
}
} // namespace

std::optional<Account> decode_account(AccountKind kind,const Object& data) {
    Account a;
    auto text=[&](int index,auto& target) {
        auto v=field(data,index);
        if (!v) return true;
        auto b=std::get_if<Bytes>(&v->data);
        if (!b) return false;
        target=std::string(b->begin(),b->end());
        return true;
    };
    auto number=[&](int index,auto& target) {
        auto v=field(data,index);
        if (!v) return true;
        auto n=std::get_if<std::int64_t>(&v->data);
        if (!n) return false;
        target=*n;
        return true;
    };
    if (kind==AccountKind::reply) {
        a.ticket="";
        if (!text(1,a.uid) || !text(2,a.user) || !number(3,a.stamp) || !text(4,a.mode) ||
            !text(5,a.ticket)) return {};
        return a;
    }
    if (kind!=AccountKind::change) a.message="";
    if (!number(1,a.code) || !text(2,a.message)) return {};
    if (kind==AccountKind::login && (!text(3,a.access) || !text(4,a.last_time) ||
        !text(5,a.last_ip) || !number(6,a.role))) return {};
    if (kind==AccountKind::change && (!text(3,a.ticket) || !number(4,a.expiry) || !text(5,a.captcha))) return {};
    return a;
}

LoginReply login(const Object& data,bool unavailable) {
    using enum AccessError;
    if (unavailable) return {connection,{},{}};
    auto a=decode_account(AccountKind::login,data);
    if (!a) return {failed,{},{}};
    if (a->code!=0 && !a->message->empty()) return {message,*a->message,{}};
    if (a->code!=0 || a->access.empty()) return {failed,{},{}};
    return {none,{},a->access};
}
Verification verify(const Object& data) {
    using enum AccessError;
    auto a=decode_account(AccountKind::reply,data);
    if (!a || !field(data,1)) return {maintenance};
    if (a->uid=="-1") return {credentials};
    if (a->uid=="-2") return {expired};
    if (a->uid=="-10") return {invalid};
    if (a->uid=="-4") return {locked};
    if (a->uid.starts_with("-3")) return {wait,wait_seconds(a->uid)};
    for (int i=2;i<=5;++i) if (!field(data,i)) return {invalid};
    if (a->mode!="0" && a->mode!="1") return {invalid};
    for (auto p:{&a->uid,&a->user,&*a->ticket}) {
        std::erase(*p,':');
        if (p->empty()) return {invalid};
    }
    if (a->uid.starts_with('-')) return {invalid};
    return {none,0,Identity{a->uid,a->user,a->mode,*a->ticket,a->stamp}};
}
TicketReply ticket(const std::vector<std::string>& fields,std::string_view expected) {
    using enum AccessError;
    if (fields.empty()) return {interrupted};
    auto& id=fields.front();
    if (id=="-1") return {credentials};
    if (id==to_string(int(protocol::Ticket::old_client))) return {old_client};
    if (id==to_string(int(protocol::Ticket::expired))) return {expired};
    if (id==to_string(int(protocol::World::disabled))) return {unreachable};
    if (fields.size()!=4 || id!=expected || fields[1].empty() || fields[2].empty() ||
        (fields[3]!="0" && fields[3]!="1")) return {interrupted};
    return {none,SessionTicket{fields[1],fields[2],fields[3]}};
}
std::string game_request(const std::string& uid,const SessionTicket& state,std::int64_t nonce,
                         std::int64_t protocol,const std::string& client,const std::string& suffix) {
    if (state.adult!="0" && state.adult!="1") return {};
    return uid+":"+state.user+":"+state.ticket+":"+to_string(nonce)+":"+to_string(protocol)+":"+
           state.adult+":"+client+":"+suffix;
}
} // namespace ktmcore::session
