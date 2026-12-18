#include <ktmcore/session/servers.hpp>
#include "../protocol/fields.hpp"
#include "../text.hpp"
#include <algorithm>
#include <cmath>

namespace ktmcore::session {
namespace {
int port(double number) {
    return number>=1 && number<=65535 && std::trunc(number)==number ? static_cast<int>(number) : 0;
}
int forwarded(const Routes& routes,const std::string& endpoint) {
    auto it=routes.forwards.find(endpoint);
    return it==routes.forwards.end()?0:port(it->second);
}
int published(const std::string& endpoint) {
    auto value=parse_integer(std::string_view(endpoint).substr(endpoint.rfind(':')+1));
    return value ? port(static_cast<double>(*value)) : 0;
}
bool ipv4(std::string_view address) {
    if (address.size()<7 || address.size()>15) return false;
    auto parts=split_fields(address,'.');
    if (parts.size()!=4) return false;
    for (auto part:parts) {
        auto value=parse_integer(part);
        if (!value || *value<0 || *value>255 || std::to_string(*value)!=part) return false;
    }
    return true;
}
} // namespace

bool valid_host(std::string_view host) {
    if (host.empty() || host.size()>253) return false;
    if (host.front()=='[') {
        if (host.back()!=']' || host.size()<4) return false;
        auto inner=host.substr(1,host.size()-2);
        return std::count(inner.begin(),inner.end(),':')>=2 &&
               inner.find_first_not_of("0123456789abcdefABCDEF:.")==inner.npos;
    }
    bool digits=true;
    for (auto label:split_fields(host,'.')) {
        if (label.empty() || label.size()>63 || label.front()=='-' || label.back()=='-') return false;
        for (char c:label) {
            const bool number=c>='0' && c<='9';
            digits=digits && number;
            if (!number && !(c>='a' && c<='z') && !(c>='A' && c<='Z') && c!='-') return false;
        }
    }
    return !digits || ipv4(host);
}

void Directory::load(const std::vector<Server>& rows,const std::vector<Server>& recommended,int64_t recent) {
    groups.clear();
    entries.clear();
    last=-1;
    if (recommended.empty()) return;
    for (const auto& row:rows) entries.emplace(row.id,Entry{row.status,row.host,row.port});
    if (entries.contains(recent)) last=recent;
    for (const auto& row:recommended) entries.emplace(row.id,Entry{row.status,row.host,row.port});
    groups.push_back({0,recommended});
    for (auto end=rows.size();end>0;) {
        auto start=(end-1)/10*10;
        groups.push_back({start+1,{rows.begin()+start,rows.begin()+end}});
        end=start;
    }
}
Selection Directory::select(int64_t id,double forwarded_port,bool direct) const {
    auto it=entries.find(id);
    if (it==entries.end()) return {SelectionError::unknown,0};
    if (it->second.status==1) return {SelectionError::maintenance,0};
    auto n=port(forwarded_port);
    if (!n && direct && valid_host(it->second.host)) {
        n=port(static_cast<double>(it->second.port));
        if (n) return {SelectionError::none,n,it->second.host};
    }
    return {n ? SelectionError::none : SelectionError::unavailable,n};
}

Visit visit(std::string user,int64_t server,std::string previous,int64_t legacy,bool sent) {
    std::erase(user,':');
    if (user.empty() || user=="-1") user="LastServerInfoID";
    if (previous.empty() && legacy>0) previous=std::to_string(legacy);
    auto ids=split_fields(previous,',');
    auto id=std::to_string(server);
    auto found=std::find(ids.begin(),ids.end(),id);
    bool send=previous.empty() || !sent || found!=ids.begin();
    if (found!=ids.end()) ids.erase(found);
    for (size_t i=0;i<std::min<size_t>(4,ids.size());i++) id.append(",").append(ids[i]);
    return {std::move(user),std::move(id),send};
}

int ServerSwitch::local_port(const Routes& routes) const {
    if (endpoint.empty()) return port(routes.home);
    auto n=forwarded(routes,endpoint);
    return n || !routes.direct ? n : published(endpoint);
}
std::string ServerSwitch::host(const Routes& routes) const {
    if (endpoint.empty() || !routes.direct || forwarded(routes,endpoint)) return {};
    return endpoint.substr(0,endpoint.rfind(':'));
}
bool ServerSwitch::go_home() {
    if (endpoint.empty()) return false;
    endpoint.clear();
    value="0:0:0:0::0";
    pending=true;
    return true;
}
bool ServerSwitch::receive(const serialization::Bytes& raw,int64_t role,const Routes& routes) {
    using namespace serialization;
    using namespace protocol::detail;
    if (pending || role<=0 || !port(routes.home)) return false;
    if (raw.empty() || raw==Bytes{16,0} || raw==Bytes{32,1} || raw==Bytes{16,0,32,1}) return go_home();
    static const Schema schema{{"transfer",{{"-","long","long","long","-","-","long","bytes","long"},
                                            {{4,Value{int64_t{1}}}}}}};
    auto row=decode_message(schema,"transfer",raw,{2,3,7,8,9});
    if (!row) return false;
    auto id=number(*row,2),server=number(*row,3),game=number(*row,4),target=number(*row,7),n=number(*row,9);
    if (!id || *id!=role || !server || *server<=0 || !game || *game<=0 || *game>INT32_MAX ||
        !target || *target<=0 || *target>INT32_MAX || !n || !port(*n)) return false;
    auto address=std::get_if<Bytes>(&field(*row,8)->data);
    if (!address || address->size()>15) return false;
    std::string host(address->begin(),address->end());
    if (!ipv4(host)) return false;
    auto key=host+":"+std::to_string(*n);
    if (!routes.direct && !forwarded(routes,key)) return false;
    endpoint=std::move(key);
    destination_role=role;
    value=std::to_string(role)+":"+std::to_string(*server)+":"+std::to_string(*game)+":"+
          std::to_string(*target)+":"+endpoint;
    pending=true;
    return true;
}
} // namespace ktmcore::session
