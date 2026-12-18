#pragma once
#include <ktmcore/session/conversion.hpp>
#include <ktmcore/state/updates.hpp>

namespace ktmcore::session {
struct MapReply {
    // malformed: PlayZone_Network.cs closes the revival frame and announces
    // that the map cannot change when the reply does not decode.
    bool close_revival=false,transfer=false,malformed=false;
    std::optional<std::pair<std::int64_t,std::int64_t>> rejection;
    std::optional<std::int64_t> error;
    std::optional<Leave> leave;
};
class MapTransition {
    Conversion conversion;
public:
    [[nodiscard]] bool waiting() const { return conversion.waiting(); }
    [[nodiscard]] std::optional<serialization::Object> forced(std::string_view,std::int64_t role,state::Entity&);
    [[nodiscard]] std::optional<serialization::Object> portal(std::int64_t role,std::int64_t gate,
        std::int64_t map,std::int64_t x,std::int64_t y,std::uint32_t attempt,bool active) const;
    // On transfer the host clears scene-local queues, retaining only owner auras.
    [[nodiscard]] MapReply receive(std::span<const std::uint8_t> body,std::int64_t role,state::Character&,
        state::Population&,protocol::Trade&,std::int64_t team,const serialization::Schema&);
    [[nodiscard]] std::optional<std::string> cancel() { return conversion.cancel(); }
};
} // namespace ktmcore::session
