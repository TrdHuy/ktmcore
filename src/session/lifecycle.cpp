#include <ktmcore/session/lifecycle.hpp>
#include <ktmcore/network/services.hpp>
#include <ktmcore/protocol/result_codes.hpp>
#include "../protocol/fields.hpp"

namespace ktmcore::session {
Ready begin_play(std::string_view reply,int role,bool transfer,bool pending) {
    bool matched=reply==std::to_string(role);
    bool active=matched && !transfer;
    return {pending?active:matched,active,active && !pending};
}
Resume resume_reply(std::string_view reply,bool redirected,bool already_retried) {
    auto code=reply.substr(0,reply.find(':'));
    if (code.empty()) return Resume::retry;
    if (redirected && !already_retried && code==std::to_string(int(protocol::World::home))) return Resume::home;
    if (network::classify_login(code)==network::LoginStatus::accepted) return Resume::enter;
    if (code==std::to_string(int(protocol::Login::closing)) ||
        code==std::to_string(int(protocol::World::closing))) return Resume::retry;
    return Resume::drop;
}
std::uint64_t Lifecycle::start(bool server) {
    ++generation;
    selecting=server;
    phase="authenticating";
    list_sent=waiting=rejected=village_error=false;
    if (!server) directory=false;
    return generation;
}
void Lifecycle::leave_roles() {
    phase=directory?"servers":"guest";
    list_sent=waiting=rejected=village_error=false;
}
void Lifecycle::failure() {
    if (village_error) {
        village_error=false;
        phase="creation";
    } else if (waiting) phase="entering";
    else if (rejected) phase="role_error";
    else leave_roles();
}
void Lifecycle::authenticated(std::uint64_t revision,bool accepted,bool gated,bool roster,bool directory_error) {
    if (revision!=generation || phase!="authenticating") return;
    list_sent=false;
    if (accepted) {
        if (!selecting && directory) phase="servers";
        else phase=roster?"roster":"creation";
    } else if (gated) failure();
    else if (selecting) leave_roles();
    else phase=directory_error?"servers":"guest";
}
void Lifecycle::back(bool exit) {
    bool pending=phase=="authenticating" && list_sent;
    if (pending) ++generation;
    if (!exit && (pending || phase=="roster" || phase=="creation" || phase=="role_error")) leave_roles();
    else if (pending || phase=="roster") {
        directory=false;
        leave_roles();
    }
}
bool Lifecycle::back_login() {
    if (phase!="servers") return false;
    directory=false;
    phase="guest";
    return true;
}
bool Lifecycle::load_villages() {
    if (phase!="roster") return false;
    phase="loading_villages";
    return true;
}
void Lifecycle::villages_loaded(bool ok) {
    if (phase!="loading_villages") return;
    if (ok) phase="creation";
    else failure();
}
int Lifecycle::select(int index,const Roster& list) {
    return phase=="roster" ? select(list.selected(index)) : 0;
}
int Lifecycle::select(int id) {
    if (phase!="roster" || id<=0) return 0;
    phase="entering";
    return id;
}
bool Lifecycle::create() {
    if (phase!="creation") return false;
    phase="creating";
    return true;
}
int Lifecycle::created(bool ok,const Roster& list) {
    if (phase!="creating") return 0;
    ok=ok && list.selected(0)>0 && list.rows().back().id>0;
    return created(ok) ? list.rows().back().id : 0;
}
bool Lifecycle::created(bool ok) {
    if (phase!="creating") return false;
    if (!ok) {
        failure();
        return false;
    }
    phase="entering";
    return true;
}
bool Lifecycle::entered(const serialization::Object& row,int expected,std::string_view sync) {
    using namespace protocol::detail;
    if (phase!="entering") return false;
    auto name=field(row,2);
    auto id=number(row,1),region=number(row,12),px=number(row,13),py=number(row,14);
    bool ok=expected>0 && id && *id==expected && name && std::holds_alternative<std::string>(name->data) &&
        region && *region>0 && px && py && sync.substr(0,sync.find(':'))==std::to_string(expected);
    return ok ? entered(true,*region,*px,*py) : entered(false,0,0,0);
}
bool Lifecycle::entered(bool ok,std::int64_t region,std::int64_t px,std::int64_t py) {
    if (phase!="entering") return false;
    if (!ok || region<=0) {
        failure();
        return false;
    }
    map=region;
    x=px;
    y=py;
    directory=waiting=rejected=village_error=false;
    phase="loading_region";
    return true;
}
void Lifecycle::leave() {
    list_sent=waiting=rejected=village_error=false;
    phase="lost";
}
bool Lifecycle::resources_failed() {
    if (phase!="playing") return false;
    phase="resource_error";
    return true;
}
bool Lifecycle::interrupted() {
    if (phase!="playing") return false;
    phase="disconnected";
    return true;
}
void Lifecycle::snapshot(bool connected,bool active,bool transfer,bool resumable) {
    if ((phase=="roster" || phase=="creation" || (phase=="entering" && waiting)) && !connected)
        leave_roles();
    if (phase!="playing") return;
    if (transfer) phase="loading_region";
    else if (!active) phase=resumable?"disconnected":"lost";
}
std::int64_t Lifecycle::pending_map() const { return phase=="loading_region"?map:0; }
void Lifecycle::finish_region(bool loaded,bool played,bool missing,bool map_error) {
    if (phase!="loading_region") return;
    if (loaded && played) phase="playing";
    else phase=missing || map_error?"resource_error":"lost";
}
bool Lifecycle::take_switch(bool pending) {
    if (phase!="playing" || !pending) return false;
    phase="disconnected";
    return true;
}
bool Lifecycle::resume(bool pending) {
    if (phase!="disconnected") return false;
    phase=pending?"entering":"reconnecting";
    return true;
}
void Lifecycle::resumed(bool success,bool resumable,bool fatal) {
    if (phase!="entering" && phase!="reconnecting") return;
    if (success) phase="loading_region";
    else if (fatal) phase="resource_error";
    else phase=resumable?"disconnected":"guest";
}
} // namespace ktmcore::session
