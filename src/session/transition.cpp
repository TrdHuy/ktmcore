#include <ktmcore/session/transition.hpp>

namespace ktmcore::session {
using std::int64_t;
using serialization::Object;
namespace {
Object request(int64_t role,int64_t gate,int64_t map,int64_t x,int64_t y,std::uint32_t attempt) {
    return {{1,{role}},{2,{gate}},{3,{map}},{4,{x}},{5,{y}},{8,{int64_t(attempt)}}};
}
} // namespace
std::optional<Object> MapTransition::forced(std::string_view text,int64_t role,state::Entity& actor) {
    auto dest=conversion.target(text,role,!actor.fields.empty());
    if (!dest) return {};
    if (dest->restore)
        for (auto i:{16,18,20}) actor.set(i,actor.number(i+1));
    return request(role,-1,dest->map,dest->x,dest->y,0);
}
std::optional<Object> MapTransition::portal(int64_t role,int64_t gate,int64_t map,int64_t x,int64_t y,
                                           std::uint32_t attempt,bool active) const {
    if (!active || waiting()) return {};
    return request(role,gate,map,x,y,attempt);
}
MapReply MapTransition::receive(std::span<const std::uint8_t> body,int64_t role,state::Character& actor,
        state::Population& population,protocol::Trade& trade,int64_t team,const serialization::Schema& schema) {
    auto message=serialization::decode_message(schema,"scmap_change",body,{1});
    if (!message) return {.close_revival=true,.malformed=true};
    state::Entity row(std::move(*message));
    if (row.number(1)!=role) return {};
    MapReply result;
    result.close_revival=true;
    auto code=row.number(7);
    if (code==5) {
        result.rejection={{row.number(8),row.number(3)}};
        return result;
    }
    conversion.reset();
    if (code!=-1) {
        result.error=code;
        return result;
    }
    if (row.number(3)<=0 || row.number(4)<0 || row.number(5)<0) return result;
    for (int i=3;i<=6;++i) actor.role.set(i+9,row.number(i));
    result.leave=conversion.leave(role,trade,team);
    actor.bots.clear();
    actor.peers.clear();
    population.clear();
    result.transfer=true;
    return result;
}
} // namespace ktmcore::session
