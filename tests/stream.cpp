#include <ktmcore/session/stream.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
using namespace ktmcore::serialization;
using namespace ktmcore::network;
int main(int argc,char**) {
    auto configure=[](Stream& s){require(s.table().configure({100,200,675,676},{},{}),"filter");};
    for(int stride:{1,3,6,8,64}) for (bool corrupt:{false,true}) {
        Stream s;
        configure(s);
        Connection link;
        require(link.open(5000,0) && link.poll(1,Peer::connected,false),"open");
        std::vector<int> sent;
        auto send=[&](int cmd,auto){sent.push_back(cmd);return true;};
        require(s.request({106,{'1'}},1,1,true,send) && !s.request({105,{}},1,1,true,send),"one request");
        s.receiver.world.bind({{1,{int64_t{1}}}});
        Bytes data{3,0,0,0,106,0,'1',7,0,0,0,138,0,'1',':','7',':','0'};
        if (corrupt) data.insert(data.end(),{1,0,0,0});
        for(size_t i=0;i<data.size();i+=stride) {
            auto chunk=std::span(data).subspan(i,std::min<size_t>(stride,data.size()-i));
            auto result=s.receive(link,chunk,1,{200,0,0},{},{});
            if (result.reply) s.receiver.context.active=true;
            if(argc>1) std::cout<<stride<<" "<<corrupt<<" "<<i<<" "<<bool(result.reply)<<" "
                <<s.receiver.context.failed<<" "<<s.receiver.world.character.role.number(7)<<"\n";
        }
        require((link.state()==State::closed)==corrupt,"close invalid length");
        require(sent==std::vector<int>{106},"single send");
    }
    Stream s;
    configure(s);
    std::vector<int> sent;
    auto send=[&](int cmd,auto){sent.push_back(cmd);return true;};
    require(s.request({105,{}},1,10,true,send),"sync");
    require(sent==std::vector<int>({105,675}),"release follows sync");
    WebSocketStream web;
    require(web.configure(5000,"ws://127.0.0.1:1/") && web.open(5000,0) && web.poll(1,Peer::connected),"open web");
    require(web.collect(Bytes{2}) && web.poll(500,Peer::connected),"partial data");
    (void)s.drain(web,1,{500,0,0},{},{});
    require(!s.timeout(web,12499) && s.timeout(web,12500) && web.reason()==CloseReason::timeout,"12s since first byte");
    s.reset();
    require(!s.request({105,{}},1,0,false,[](int cmd,auto){return cmd!=675;}) && !s.waiting(),"report failed");
    require(s.request({105,{}},1,0,false,send),"new sync");
    WebSocketStream next;
    require(next.configure(5000,"ws://127.0.0.1:1/") && next.open(5000,0) && next.poll(1,Peer::connected),"fresh");
    require(next.collect(Bytes{2,0,0,0,105,0}) && next.poll(2,Peer::connected),"received");
    auto result=s.drain(next,1,{2,0,0},{},{});
    require(result.reply && result.reply->empty() && !s.waiting(),"zero-size reply");
}
