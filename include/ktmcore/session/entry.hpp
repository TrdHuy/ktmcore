#pragma once
#include <ktmcore/session/batch.hpp>
namespace ktmcore::session {
// One instance per role selection. The host drives asynchronous requests and
// loads preferences from role field 52 after the sync succeeds.
class Entry {
    enum class Stage { idle,role,sync,ready,play };
    Stage stage=Stage::idle;
    int id=0;
    std::optional<serialization::Object> pending;
    GateResult rejection{GateError::none};
public:
    [[nodiscard]] GateResult error() const { return rejection; }
    [[nodiscard]] std::optional<serialization::Frame> start(Receiver&,int role,std::string_view user,
                                                            std::string_view device,std::string_view identifier);
    [[nodiscard]] std::optional<serialization::Frame> role_reply(Receiver&,const serialization::Bytes&,
                                                                 const serialization::Schema&,std::int64_t protocol_ms);
    [[nodiscard]] bool synchronized(Receiver&,std::string_view reply,std::int64_t protocol_ms);
    // Can also restart play after a map transfer for this role.
    [[nodiscard]] std::optional<serialization::Frame> play();
    [[nodiscard]] bool play_reply(Receiver&,std::string_view reply,std::string_view device,std::int64_t frame_ms,
                                  std::optional<std::string> preferences,const Send&);
};
} // namespace ktmcore::session
