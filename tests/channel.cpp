#include <ktmcore/network/channel.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::serialization;
using namespace ktmcore::network;

namespace {
Bytes make(std::uint16_t id, Bytes body) {
    Bytes result{std::uint8_t(body.size()+2),0,0,0,std::uint8_t(id),std::uint8_t(id>>8)};
    result.insert(result.end(),body.begin(),body.end());
    return result;
}
void append(Bytes& target,const Bytes& source) { target.insert(target.end(),source.begin(),source.end()); }
} // namespace

int main(int argc, char**) {
    Channel channel;
    require(channel.table().configure({100,109},{{1,58},{20,58}},{50079}), "table");
    Connection link;
    require(link.open(2000,0) && link.poll(1,Peer::connected,false),"open");
    auto data = make(106,{'7'});
    append(data,make(109,{}));
    append(data,make(20,{'a'}));
    append(data,make(20,{':'}));
    append(data,make(50079,{1,2}));
    auto parsed = channel.receive(link,data,0);
    require(parsed.size() == 3 && parsed.front().command == 106 && parsed[1].command == 20 &&
            parsed.back().command == 50079 && link.received_size() == data.size(),"filtered commands");
    append(data,{1,0,0,0});
    require(channel.receive(link,data,0) == parsed && channel.failed() &&
            link.reason() == CloseReason::receive,"prefix before failure");
    require(channel.receive(link,data,0).empty(),"closed");
    channel.reset();
    WebSocketStream web;
    require(web.configure(2000,"ws://127.0.0.1:2001/game") && web.open(2000,0) && web.poll(1,Peer::connected),"open web");
    require(web.collect(data) && web.poll(2,Peer::connected),"web read");
    require(channel.drain(web,0) == parsed && channel.failed() && web.reason() == CloseReason::receive,"web parity");
    if (argc == 1) return 0;
    for (int step : {1,2,4,7,64}) {
        for (int offset : {0,2}) {
            channel.reset();
            Connection tcp;
            require(tcp.open(2000,0) && tcp.poll(1,Peer::connected,false),"fresh peer");
            for (std::size_t start=0; start<data.size(); start+=step) {
                auto chunk = std::span(data).subspan(start,std::min<std::size_t>(step,data.size()-start));
                auto frames = channel.receive(tcp,chunk,offset);
                std::cout << step << ' ' << offset << ' ' << start << ' ' << channel.failed();
                for (auto& frame : frames) std::cout << ' ' << frame.command << ',' << frame.body.size();
                std::cout << '\n';
            }
        }
    }
}
