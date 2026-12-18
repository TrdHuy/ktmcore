#include <ktmcore/session/world_login.hpp>
#include "../text.hpp"
#include <ktmcore/session/lifecycle.hpp>
#include <algorithm>
namespace ktmcore::session {
using namespace serialization;
using std::to_string;
void WorldLogin::reset() {
    ++generation;
    expected=server=selected=0;
    session.reset();
    previous=-1;
    suspended=retried=false;
    list=Roster{};
    starts.clear();
    user.clear();
    client.clear();
}
Frame WorldLogin::request(int command,std::string body) {
    expected=command;
    return {command,Bytes(body.begin(),body.end())};
}
std::optional<Frame> WorldLogin::authorize(const Identity& verified,int server_id,
                                          std::int64_t version,std::string product) {
    reset();
    if (verified.uid.starts_with('-')) return {};
    server=server_id;
    protocol=version;
    client=std::move(product);
    user=verified.uid;
    return request(20,to_string(protocol)+":"+user+":"+verified.user+":"+to_string(verified.stamp)+":"+
                      verified.mode+":"+verified.ticket);
}
LoginStep WorldLogin::receive(Receiver& r,std::uint64_t revision,int command,
                              std::string_view reply,std::uint64_t now) {
    LoginStep next;
    if (revision!=generation || !expected || expected!=command) {
        next.access=AccessError::interrupted;
        return next;
    }
    expected=0;
    auto first=reply.substr(0,reply.find(':'));
    switch(command) {
    case 20: {
        std::vector<std::string> fields;
        for (auto part:split_fields(reply)) fields.emplace_back(part);
        auto result=ticket(fields,user);
        if (!result.identity) {
            next.access=result.error;
            break;
        }
        session=std::move(result.identity);
        next.reconnect_ms=150;
        next.packet=request(100,game_request(user,*session,-1,protocol,client,r.route.suffix()));
        break;
    }
    case 100:
        if (suspended) {
            const auto action=resume_reply(first,r.route.redirected(),retried);
            if (action==Resume::home && r.route.go_home()) {
                retried=true;
                next.reconnect_ms=2500;
                next.packet=reconnect(r);
                break;
            }
            if (first.empty()) break;
            (void)r.pulse.heart.sign_in(first);
            next.status=network::classify_login(first);
            if (action==Resume::drop) {
                r.disconnect(false);
                reset();
            } else if (action==Resume::enter) {
                previous=r.pulse.heart.token();
                next.success=true;
                suspended=false;
            }
            break;
        }
        (void)r.pulse.heart.sign_in(first);
        next.status=network::classify_login(first);
        if (*next.status!=network::LoginStatus::accepted) {
            reset();
            break;
        }
        r.resumable=true;
        r.gate.start(now);
        next.packet=request(101,user+":"+to_string(server));
        break;
    case 101:
        if (first=="0") {
            next.packet=request(40000,user+":"+session->user);
            break;
        }
        list=Roster::parse(reply);
        selected=0;
        next.success=choose(0);
        if (!next.success) next.gate=list_error(reply);
        break;
    case 40000:
        starts=villages(reply);
        next.success=!starts.empty();
        next.invalid_villages=!reply.empty() && !next.success;
        break;
    case 102:
        next.creation=creation_result(reply);
        if (next.creation.error==NameError::none) {
            list=Roster::parse(reply);
            selected=0;
            if (choose(0)) {
                selected=list.rows().back().id;
                next.success=selected>0;
            }
        }
        break;
    }
    return next;
}
void WorldLogin::interrupted(Receiver& r) {
    ++generation;
    expected=0;
    previous=r.pulse.heart.token();
    suspended=session.has_value() && selected>0;
    retried=false;
    r.disconnect(true);
    r.resumable=suspended;
}
std::optional<Frame> WorldLogin::reconnect(Receiver& r) {
    if (!suspended || expected || !session || !r.route.allows(selected)) return {};
    ++generation;
    r.route.pending=false;
    r.context.pending=false;
    return request(100,game_request(user,*session,previous,protocol,client,r.route.suffix()));
}
bool WorldLogin::choose(int slot) {
    auto id=list.selected(slot);
    if (id<=0) return false;
    selected=id;
    return true;
}
std::optional<Frame> WorldLogin::create(int sex,std::string_view name,int village) {
    if (!session || expected || (sex!=0 && sex!=1) || list.rows().size()>=4 ||
        std::ranges::find(starts,village)==starts.end()) return {};
    return request(102,create_role(user+":"+session->user,sex,name,server,village));
}
} // namespace ktmcore::session
