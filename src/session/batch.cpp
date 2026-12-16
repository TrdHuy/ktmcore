#include <ktmcore/session/batch.hpp>
namespace ktmcore::session {
BatchResult Receiver::batch(std::span<const serialization::Frame> frames,int expected,std::int64_t role,
                            PulseTime time,const serialization::Schema& schema,const Observe& observe) {
    constexpr Commands codes{104,105,106,130,14000,23,112,613,675};
    Ingest ingest(codes,expected,role);
    BatchResult out;
    for (const auto& f:frames) {
        context.pending=route.pending;
        auto decision=ingest.route(f,context);
        if (decision.target==Target::stop) { out.stopped=true; break; }
        if (decision.acknowledge) gate.acknowledge(time.frame_ms);
        if (decision.timing==Timing::received) pulse.timing.received(f.command,time.frame_ms);
        else if (decision.timing==Timing::clear) pulse.timing.clear_waiting();
        if (decision.target==Target::switch_server) {
            if (resumable && route.receive(f.body,role,routes)) {
                context.pending=true;
                out.stopped=true;
                break;
            }
            out.blocked_switch=true;
            continue;
        }
        if (decision.target==Target::release) {
            release.receive(std::string(f.body.begin(),f.body.end()));
            continue;
        }
        if (decision.target!=Target::gameplay && decision.target!=Target::inventory) continue;
        if (f.command==codes.clock || f.command==codes.ping) continue;
        if (f.command==23) {
            pulse.heart.sync(role,f.body,time.wall_ms);
            continue;
        }
        if (f.command==831 || f.command==832) {
            auto ticks=std::int64_t(std::uint64_t(time.protocol_ms)*10000);
            pulse.timing.adjust(role,std::string(f.body.begin(),f.body.end()),ticks,
                                f.command==831?network::Sync::periodic:network::Sync::server);
            continue;
        }
        auto event=world.receive(f,schema,context.active && !context.transfer,time.frame_ms);
        if (event.map_reply && event.map_reply->transfer) {
            context.active=false;
            context.transfer=true;
            out.stopped=true;
        }
        if (observe) observe(f,event.handled?&event:nullptr);
        if (out.stopped) break;
    }
    if (!context.failed) out.reply=ingest.reply();
    return out;
}
} // namespace ktmcore::session
