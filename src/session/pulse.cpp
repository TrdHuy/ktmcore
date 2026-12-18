#include <ktmcore/session/pulse.hpp>
#include <ktmcore/serialization/message.hpp>

namespace ktmcore::session {
bool Pulse::heartbeat(const Report& r,PulseTime t,const Send& send) {
    if (!r.active || r.transfer || !timing.due(23,t.frame_ms)) return true;
    auto data=heart.due(r.role,t.wall_ms);
    if (data.empty()) return true;
    if (!send(23,data)) return false;
    timing.sent(23,t.frame_ms);
    return true;
}
ReportResult Pulse::position(const Report& r,PulseTime t,bool debug,const Send& send) {
    using namespace serialization;
    using enum ReportResult;
    if (!r.active || r.transfer) return ok;
    if (timing.due(112,t.frame_ms)) {
        static const Schema schema{{"position",{{"int","int","int","int","*int"},{}}}};
        List ids;
        ids.reserve(r.peers.size());
        for (auto id:r.peers) ids.push_back({id});
        auto data=encode_message(schema,"position",{{1,{r.role}},{2,{r.map}},{3,{r.x}},
                                                    {4,{r.y}},{5,{std::move(ids)}}});
        if (!data || !send(112,*data)) return send_failed;
        timing.sent(112,t.frame_ms);
    }
    if (!timing.ready(613,t.frame_ms)) return ok;
    auto sample=timing.sample(r.role,t.frame_ms,t.wall_ms);
    if (!sample.empty() && !send(613,Bytes(sample.begin(),sample.end()))) return send_failed;
    if (timing.expired(debug)) return expired;
    auto request=timing.clock_request(r.role,t.protocol_ms);
    if (!request.empty() && !send(831,Bytes(request.begin(),request.end()))) return send_failed;
    return ok;
}
} // namespace ktmcore::session
