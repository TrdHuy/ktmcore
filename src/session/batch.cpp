#include <ktmcore/session/batch.hpp>
namespace ktmcore::session {
namespace {
// Only forms whose driver calls Proto.unwrap opt into zlib. Text, raw protobuf
// (including submission windows and bag reload) and request replies stay intact.
bool compressed(const serialization::Frame& f) {
    if (!Receiver::zlib_header(f.body)) return false;
    switch (f.command) {
    case 26: case 107: case 110: case 111: case 119: case 120: case 122: case 123: case 125:
    case 129: case 130: case 137: case 142: case 143: case 146: case 147: case 154: case 156:
    case 159: case 166: case 173: case 176: case 206: case 211: case 244: case 365: case 366:
    case 408: case 413: case 428: case 541: case 543: case 553: case 616: case 634: case 637:
    case 850: case 14000: case 45000: case 45009: case 45010: case 45011: case 45012: case 45013:
    case 45014: case 45015: case 45016: case 45017: case 45018: case 45019: case 45020: case 45021:
    case 45022: case 45023: case 45025: case 50003: case 50005: case 50007: case 50009: case 50010:
    case 50012: case 50018: case 50020: case 50021: case 50023: case 50024: case 50027: case 50030:
    case 50032: case 50039: case 50042: case 50043: case 50050: case 50060: case 50061: case 50062:
    case 50063: case 50064: case 50065: case 50066: case 50071: case 50073: case 50076: case 50081:
    case 50085: case 50087: case 50092: case 50099: case 50101: case 50102: case 50105: case 50106:
    case 50109: case 50114: case 50115: case 50123: case 50124: case 50134: case 50150: case 50153:
    case 50154: return true;
    default: return false;
    }
}
} // namespace
bool Receiver::maintain(std::int64_t role,bool waiting,bool draining,PulseTime time,const Send& send) {
    if (context.failed) return false;
    if (draining) return true;
    switch (gate.check(time.frame_ms)) {
    case GateAction::close: return false;
    case GateAction::ping: {
        auto data=pulse.heart.packet(waiting?role:-1,time.wall_ms);
        if (data.empty() || !send || !send(23,data)) return false;
        pulse.timing.sent(23,time.frame_ms);
        break;
    }
    case GateAction::none: break;
    }
    return true;
}
void Receiver::disconnect(bool preserve_role) {
    World clean;
    clean.items=std::move(world.items);
    clean.titles=std::move(world.titles);
    if (preserve_role) {
        clean.character.role=std::move(world.character.role);
        clean.goods=std::move(world.goods);
        (void)clean.goods.storage.replace(1,{});
        (void)clean.goods.snapshot();
    } else {
        route=ServerSwitch{};
        resumable=false;
    }
    world=std::move(clean);
    pulse.heart.reset();
    pulse.timing=network::Timing(pulse.timing.offset());
    gate=RoleGate{};
    context={};
    (void)release.take_warning();
}
BatchResult Receiver::batch(std::span<const serialization::Frame> frames,int expected,std::int64_t role,
                            PulseTime time,const serialization::Schema& schema,const Observe& observe) {
    constexpr Commands codes{104,105,106,130,14000,23,112,613,675};
    Ingest ingest(codes,expected,role);
    BatchResult out;
    for (const auto& raw:frames) {
        context.pending=route.pending;
        auto decision=ingest.route(raw,context);
        if (decision.target==Target::stop) { out.stopped=true; break; }
        if (decision.acknowledge) gate.acknowledge(time.frame_ms);
        if (decision.timing==Timing::received) pulse.timing.received(raw.command,time.frame_ms);
        else if (decision.timing==Timing::clear) pulse.timing.clear_waiting();
        std::optional<serialization::Frame> unpacked;
        bool switching=decision.target==Target::switch_server;
        if (inflate && (switching || decision.target==Target::gameplay || decision.target==Target::inventory)
            && compressed(raw)) {
            constexpr std::size_t limit=inflate_limit;
            auto body=inflate(raw.body,limit);
            if (!body || body->size()>limit || (switching && body->empty())) {
                if (!body || body->size()>limit) ++out.inflate_errors;
                if (switching) out.blocked_switch=true;
                continue;
            }
            unpacked.emplace(serialization::Frame{raw.command,std::move(*body)});
        }
        auto& f=unpacked?*unpacked:raw;
        if (switching) {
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
