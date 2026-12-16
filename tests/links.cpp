#include <ktmcore/network/websocket.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::network;
using ktmcore::serialization::Bytes;
int main(int argc,char**) {
    WebSocketStream early;
    require(early.configure(1,"ws://127.0.0.1:2/") && early.open(1,0) && early.collect(Bytes{7}) &&
            early.poll(15000,Peer::connecting) && !early.deadline() && early.state()==State::opening &&
            early.poll(15001,Peer::connected) && early.state()==State::open && early.read()==Bytes{7},
            "first buffered byte before open cancels timeout");
    for (int status=0;status<3;++status) for (int count:{0,1,15,16,17,32,33})
    for (int invalid=0;invalid<=1;++invalid) {
        WebSocketStream web;
        require(web.configure(1000,"ws://127.0.0.1:7000") && web.open(1000,0),"open");
        for (int i=0;i<count;++i) require(web.collect(Bytes{1}),"collect");
        if (invalid) require(!web.collect({},true),"bad packet");
        auto peer=status==0 ? Peer::connecting : status==1 ? Peer::connected : Peer::closed;
        std::size_t received=0;
        for (int t=0;t<=3;++t) {
            bool ok=web.poll(t,peer);
            auto state=int(web.state());
            auto draining=web.draining();
            auto batch=web.read();
            received+=batch.size();
            require(web.received_size()==received,"count bytes before open");
            if (!batch.empty()) require(state==int(status==1?State::open:State::opening),"no false open");
            if (argc>1) std::cout<<ok<<" "<<state<<" "<<draining<<" "<<batch.size()<<" "
                <<int(web.state())<<" "<<int(web.reason())<<" "<<web.received_size()<<"\n";
        }
    }
}
