#pragma once
#include <ktmcore/network/channel.hpp>
#include <ktmcore/session/batch.hpp>
namespace ktmcore::session {
// Host polls one transport, then calls receive (native) or drain (browser).
// Call reset when replacing it. Requests and observers run synchronously.
class Stream {
    network::Channel channel;
    int expected=-1;
    std::optional<ReplyWatch> watch;
    BatchResult dispatch(std::span<const serialization::Frame>,bool received,bool closed,
                         std::int64_t role,PulseTime,const serialization::Schema&,const Observe&);
    void cancel() { watch.reset(); expected=-1; }
public:
    Receiver receiver;
    [[nodiscard]] auto& table() { return channel.table(); }
    [[nodiscard]] bool waiting() const { return bool(watch); }
    void reset();
    [[nodiscard]] bool request(const serialization::Frame&,std::int64_t role,std::uint64_t now,
                               bool awaiting_transport,const Send&);
    template<class Link>
    [[nodiscard]] bool timeout(Link& link,std::uint64_t now) {
        if (!watch || !watch->expired(now)) return false;
        link.close(network::CloseReason::timeout);
        cancel();
        return true;
    }
    [[nodiscard]] BatchResult receive(network::Connection&,std::span<const std::uint8_t>,std::int64_t role,
        PulseTime,const serialization::Schema&,const Observe&,std::uint16_t offset=0);
    [[nodiscard]] BatchResult drain(network::WebSocketStream&,std::int64_t role,
        PulseTime,const serialization::Schema&,const Observe&,std::uint16_t offset=0);
};
} // namespace ktmcore::session
