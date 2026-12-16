#include <ktmcore/session/servers.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
using namespace ktmcore::serialization;
int main(int argc,char**) {
    for (auto previous : {"","2","1,2,3","1,1,2,2,3","4,3,2,1,0","0,,1"}) {
        auto history=visit(":-:1",2,previous,0,true);
        require(history.user=="LastServerInfoID" && history.send==(std::string_view(previous)!="2"),"history");
        if (argc>1) std::cout<<history.recent<<'\n';
    }
    require(!visit("test",4,"",4,true).send && visit("test",4,"",4,false).send,"legacy");
    Directory directory;
    std::vector<Server> servers;
    for (int i=1;i<22;++i) servers.push_back({i,"",i,""});
    directory.load(servers,{{1,"",4,""},{25,"",4,""}},25);
    require(directory.groups.size()==4 && directory.groups[1].first==21 &&
            directory.groups.back().rows.size()==10 && directory.last==-1,"groups");
    require(directory.select(1,10).error==SelectionError::maintenance &&
            directory.select(22,10).error==SelectionError::unknown &&
            directory.select(25,123).port==123 && directory.select(25,3.2).port==0,"selection");
    directory.load(servers,{},3);
    require(directory.groups.empty() && directory.last==-1,"reset failed list");

    for (auto host : {"127.0.0.1","0.0.0.0","1.0.0.01","1.0.0.256","a.0.1.2","1.0.0.0.","1.0.0.0:4"})
    for (int port : {1,0,65535,65536}) {
        auto endpoint=std::string(host)+":"+std::to_string(port);
        Routes routes{7000,{{endpoint,3000}}};
        ServerSwitch state;
        std::string_view address(host);
        Bytes raw{16,2,24,3,56,4,66,static_cast<uint8_t>(address.size())};
        raw.insert(raw.end(),address.begin(),address.end());
        raw.push_back(72);
        unsigned p=port;
        while (p>=128) { raw.push_back((p&127)|128);p>>=7; }
        raw.push_back(p);
        require(!state.receive(raw,3,routes) && !state.receive(raw,2,Routes{7000,{}}),"reject invalid route");
        bool accepted=state.receive(raw,2,routes);
        if (argc>1) std::cout<<accepted<<" "<<state.local_port(routes)<<" "<<state.suffix()<<'\n';
        require(accepted==(port>0 && port<=65535 && (address=="127.0.0.1" || address=="0.0.0.0")),"address");
        if (!accepted) continue;
        require(!state.receive({},2,routes),"pending");
        state.pending=false;
        require(!state.receive(Bytes{16},2,routes) && state.local_port(routes)==3000,"atomic");
        require(state.receive(Bytes{16,0,32,1},2,routes) && state.local_port(routes)==7000,"return");
        state.pending=false;
        require(!state.receive({},2,routes),"already home");
    }
}
