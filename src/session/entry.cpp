#include <ktmcore/session/entry.hpp>
#include <ktmcore/session/lifecycle.hpp>
#include "../protocol/fields.hpp"

namespace ktmcore::session {
using namespace serialization;
using namespace protocol::detail;
namespace {
Frame request(int cmd,std::string text) {return {cmd,Bytes(text.begin(),text.end())};}
std::int64_t ticks(std::int64_t ms) {return std::int64_t(std::uint64_t(ms)*10000);}
} // namespace
std::optional<Frame> Entry::start(Receiver& receiver,int role,std::string_view user,std::string_view device,
                                  std::string_view identifier) {
    *this=Entry{};
    if (role<=0) return {};
    id=role;
    receiver.world.entering();
    stage=Stage::role;
    return request(104,std::string(user)+":"+std::to_string(id)+":"+std::string(identifier)+":"+std::string(device));
}
std::optional<Frame> Entry::role_reply(Receiver& receiver,const Bytes& bytes,const Schema& schema,std::int64_t ms) {
    if (stage!=Stage::role) return {};
    stage=Stage::idle;
    if (bytes.empty()) return {};
    std::optional<Bytes> output;
    if (receiver.inflate && Receiver::zlib_header(bytes)) {
        output=receiver.inflate(bytes,Receiver::inflate_limit);
        if (!output || output->size()>Receiver::inflate_limit) {
            rejection=init_error(0,0);
            return {};
        }
    }
    auto& body=output?*output:bytes;
    auto row=decode_message(schema,"role_data",body,{1,2,12,13,14});
    if (!row || !number(*row,1) || *number(*row,1)!=id || !field(*row,2)
        || !std::holds_alternative<std::string>(field(*row,2)->data)) {
        auto failed=decode_message(schema,"role_data",body,{1});
        auto code=failed?number(*failed,1):nullptr,seconds=failed?number(*failed,60):nullptr;
        rejection=init_error(code?*code:0,seconds?*seconds:0);
        return {};
    }
    auto map=number(*row,12);
    if (!map || *map<=0) return {};
    pending=std::move(row);
    stage=Stage::sync;
    return request(105,std::to_string(id)+":"+std::to_string(ticks(ms)));
}
bool Entry::synchronized(Receiver& r,std::string_view reply,std::int64_t ms) {
    if (stage!=Stage::sync) return false;
    stage=Stage::idle;
    auto row=std::exchange(pending,std::nullopt);
    if (reply.substr(0,reply.find(':'))!=std::to_string(id)) return false;
    r.pulse.timing.adjust(id,reply,ticks(ms),network::Sync::initial);
    r.world.bind(std::move(*row));
    stage=Stage::ready;
    return true;
}
std::optional<Frame> Entry::play() {
    if (stage!=Stage::ready) return {};
    stage=Stage::play;
    return request(106,std::to_string(id));
}
bool Entry::play_reply(Receiver& r,std::string_view reply,std::string_view device,std::int64_t now,
                       std::optional<std::string> preferences,const Send& send) {
    if (stage!=Stage::play) return false;
    stage=Stage::ready;
    auto ready=begin_play(reply,id,r.context.transfer,r.route.pending);
    r.context.active=ready.active;
    if (!ready.announce) return ready.accepted;
    r.pulse.timing.enter(now);
    auto emit=[&](int cmd,const std::string& s){
        return send && send(cmd,{reinterpret_cast<const std::uint8_t*>(s.data()),s.size()});
    };
    if (!emit(688,std::to_string(id)+":"+std::string(device))) return false;
    if (auto cancel=r.world.transition.cancel();cancel && !emit(172,*cancel)) return false;
    if (!emit(124,"")) return false;
    if (preferences) {
        if (!emit(50015,*preferences)) return false;
        write(r.world.character.role.fields,52,{std::move(*preferences)});
    }
    return true;
}
} // namespace ktmcore::session
