#pragma once
#include <ktmcore/session/access.hpp>
#include <ktmcore/session/batch.hpp>
#include <ktmcore/network/services.hpp>
namespace ktmcore::session {
struct LoginStep {
    std::optional<serialization::Frame> packet;
    bool success=false;
    int reconnect_ms=0;
    AccessError access=AccessError::none;
    std::optional<network::LoginStatus> status;
    GateError gate=GateError::none;
    CreationResult creation{NameError::none};
    bool invalid_villages=false;
};
// The host owns sockets, timers and SDK verification. Each reply must carry
// the generation of the authorization that created the outstanding request.
class WorldLogin {
    std::uint64_t generation=0;
    int expected=0,server=0,selected=0;
    std::int64_t protocol=0;
    std::int64_t previous=-1;
    bool suspended=false,retried=false;
    std::string user,client;
    std::optional<SessionTicket> session;
    Roster list;
    std::vector<int> starts;
    serialization::Frame request(int command,std::string body);
public:
    void reset();
    [[nodiscard]] auto revision() const {return generation;}
    [[nodiscard]] auto role() const {return selected;}
    [[nodiscard]] const auto& roster() const {return list;}
    [[nodiscard]] const auto& locations() const {return starts;}
    void interrupted(Receiver&);
    [[nodiscard]] std::optional<serialization::Frame> reconnect(Receiver&);
    [[nodiscard]] std::optional<serialization::Frame> authorize(const Identity&,int server,
        std::int64_t protocol,std::string client);
    [[nodiscard]] LoginStep receive(Receiver&,std::uint64_t revision,int command,
                                    std::string_view reply,std::uint64_t now);
    bool choose(int slot);
    [[nodiscard]] std::optional<serialization::Frame> create(int sex,std::string_view name,int village);
};
} // namespace ktmcore::session
