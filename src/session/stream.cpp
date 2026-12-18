#include <ktmcore/session/stream.hpp>
namespace ktmcore::session {
using namespace serialization;
void Stream::reset() {
    cancel();
    channel.reset();
    receiver.context.failed=false;
}
bool Stream::request(const Frame& f,std::int64_t role,std::uint64_t now,bool awaiting_transport,const Send& send) {
    if (watch || channel.failed() || !send || !send(f.command,f.body)) return false;
    if (f.command==105) {
        auto report=receiver.release.report(role);
        if (!send(675,Bytes(report.begin(),report.end()))) return false;
    }
    expected=f.command;
    watch.emplace(now,awaiting_transport);
    return true;
}
BatchResult Stream::dispatch(std::span<const Frame> frames,bool received,bool closed,std::int64_t role,
                             PulseTime time,const Schema& schema,const Observe& observe) {
    if (watch && received) watch->received(time.frame_ms);
    receiver.context.failed=channel.failed();
    auto result=receiver.batch(frames,expected,role,time,schema,observe);
    if (result.reply || result.stopped || closed || receiver.context.failed) cancel();
    return result;
}
BatchResult Stream::receive(network::Connection& link,std::span<const std::uint8_t> bytes,std::int64_t role,
                            PulseTime time,const Schema& schema,const Observe& observe,std::uint16_t offset) {
    auto frames=channel.receive(link,bytes,offset);
    return dispatch(frames,!bytes.empty(),link.state()==network::State::closed,role,time,schema,observe);
}
BatchResult Stream::drain(network::WebSocketStream& link,std::int64_t role,PulseTime time,
                          const Schema& schema,const Observe& observe,std::uint16_t offset) {
    auto received=link.readable();
    auto frames=channel.drain(link,offset);
    return dispatch(frames,received,link.state()==network::State::closed,role,time,schema,observe);
}
} // namespace ktmcore::session
