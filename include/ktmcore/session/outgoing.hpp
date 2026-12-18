#pragma once
#include <ktmcore/protocol/forge.hpp>
#include <ktmcore/serialization/framing.hpp>
namespace ktmcore::session {
// An immutable snapshot for one host action. Returned frames are unmasked.
// The host records command 107 in Timing only after a successful send.
struct Outgoing {
    using Number=std::int64_t;
    using Packet=std::optional<serialization::Frame>;
    const serialization::Schema& schema;
    Number role;
    bool active;
    [[nodiscard]] Packet sit(Number x,Number y,Number direction,Number server_ms) const;
    [[nodiscard]] Packet move(Number x,Number y,Number to_x,Number to_y,std::string path) const;
    [[nodiscard]] Packet stop(Number x,Number y,Number direction,Number server_ms) const;
    [[nodiscard]] Packet cast(Number skill,Number direction,Number target,Number x,Number y) const;
    [[nodiscard]] Packet use(const std::vector<Number>& ids) const;
    [[nodiscard]] Packet allocate(const std::vector<Number>& points) const;
    [[nodiscard]] Packet revive(Number method) const;
    [[nodiscard]] Packet chat(std::string name,std::string to,std::string content,Number channel) const;
    [[nodiscard]] Packet answer(Number id,Number kind,bool accepted,std::u32string_view value) const;
    [[nodiscard]] Packet profile(std::string_view keys) const;
    [[nodiscard]] Packet gift(std::string code) const;
    [[nodiscard]] Packet forge(int cmd,const protocol::ForgeOrder&) const;
    [[nodiscard]] Packet submission(bool gear,serialization::Object item,serialization::List rows,std::string tag) const;
private:
    Packet encode(int cmd,std::string_view layout,const serialization::Object&) const;
};
} // namespace ktmcore::session
