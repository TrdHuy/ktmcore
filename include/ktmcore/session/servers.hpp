#pragma once
#include <ktmcore/serialization/message.hpp>

namespace ktmcore::session {
using std::int64_t;
struct Server {
    int64_t id;
    std::string name;
    int64_t status;
    std::string message;
};
struct Group {
    std::size_t first; // One-based ordinal or zero for recommendations.
    std::vector<Server> rows;
};
enum class SelectionError { none, unknown, maintenance, unavailable };
struct Selection {
    SelectionError error;
    int port;
};
class Directory {
    std::map<int64_t,int64_t> statuses;
public:
    std::vector<Group> groups;
    int64_t last=-1;
    void load(const std::vector<Server>& rows,const std::vector<Server>& recommended,int64_t recent);
    [[nodiscard]] Selection select(int64_t id,double forwarded_port) const;
};
struct Visit {
    std::string user;
    std::string recent;
    bool send;
};
// Storage and digest functions stay on the host.
[[nodiscard]] Visit visit(std::string user,int64_t server,std::string previous,int64_t legacy,bool sent);
struct Routes {
    double home;
    std::map<std::string,double> forwards;
};
class ServerSwitch {
    std::string endpoint;
    std::int64_t destination_role=0;
    std::string value="0:0:0:0::0";
public:
    bool pending=false;
    [[nodiscard]] bool redirected() const { return !endpoint.empty(); }
    [[nodiscard]] bool allows(std::int64_t role) const { return endpoint.empty() || role==destination_role; }
    [[nodiscard]] const std::string& suffix() const { return value; }
    [[nodiscard]] int local_port(const Routes&) const;
    // Caller decompresses first. An empty body means return home, never a decompression error.
    bool receive(const serialization::Bytes& raw,int64_t role,const Routes&);
    bool go_home();
};
} // namespace ktmcore::session
