#include <ktmcore/network/connection.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::network;
using ktmcore::serialization::Bytes;
int main(int argc,char**) {
    for (int first:{-1,0,1,3}) for (int next:{-1,0,1,2,4}) {
        Connection link;
        int budget=first;
        auto put=[&](auto data)->std::optional<std::size_t>{
            if (budget<0) return {};
            return std::min(data.size(),std::size_t(budget));
        };
        require(link.open(123,0,true) && link.poll(1,Peer::connected,false,put),"connect");
        bool one=link.send(Bytes{1,2,3},100,put);
        bool two=link.send(Bytes{4,5},102,put);
        budget=next;
        bool ok=link.poll(2,Peer::connected,true,put);
        auto& conn=link;
        if (argc>1) std::cout<<one<<" "<<two<<" "<<ok<<" "<<int(conn.state())<<" "
            <<int(conn.reason())<<" "<<conn.sent_size()<<" "<<conn.pending().size()<<"\n";
        if (first<0) require(!one && !two && conn.sent_size()==3 && conn.last_send()==0,"count failed packet");
        if (first>=0 && next>=0) require(one && two && conn.sent_size()==5 && conn.last_send()==102,"count once");
    }
    Connection failed;
    require(!failed.open(10,0,false) && !failed.open(10,0,true) &&
           failed.reason()==CloseReason::connect,"failed connection single use");
    Connection n;
    require(n.open(10,1,true) && n.poll(2,Peer::connected,false,{}) ,"open");
    n.close(CloseReason::receive);
    require(
            n.reason()==CloseReason::receive,"receive failure");
}
