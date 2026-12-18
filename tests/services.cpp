#include <ktmcore/network/services.hpp>
#include "test_support.hpp"
#include <iostream>

using namespace ktmcore::network;
int main(int argc, char**) {
    auto request = read_request("/example",Query{{"a","one%20two"},{"b","3"}});
    require(request.url == "/example?a=one%20two&b=3" && request.redirects == 0 && request.seconds == 10,"prepared query");
    require(read_request("endpoint",Query{}).url == "endpoint?" && read_request("endpoint").url == "endpoint","empty fields");
    auto post = post_request("/endpoint",Content::form,0);
    require(post.header == "Content-Type: application/x-www-form-urlencoded" && post.redirects == 0 && !post.seconds,
            "untimed login");
    require(wall_time_ms(123,60) == 62135600400123LL,"local bias");
    TrafficTotals totals;
    Connection tcp;
    require(tcp.open(5,0) && tcp.poll(0,Peer::connected,false) && tcp.submit(ktmcore::serialization::Bytes{1,2},1),
            "tcp setup");
    tcp.received(3);
    totals.observe(tcp);
    totals.observe(tcp);
    totals.end_session();
    WebSocketStream ws;
    require(ws.configure(5,"ws://127.0.0.1:2000/") && ws.open(5,1) && ws.poll(2,Peer::connected) &&
            ws.begin_write(5,0)==Submit::ready && ws.complete_write(true,3),"web setup");
    totals.observe(ws);
    require(totals.sent() == 7 && totals.received() == 3 && ws.last_send() == 3,"shared counters");
    if (argc == 1) return 0;
    for (auto value : {"x","-1","-2","-11006","-3","-10","-100","-13","0","4"}) {
        auto reason = classify_login(value);
        std::cout << static_cast<int>(reason) << '\n';
    }
    for (auto result : {Transfer::complete,Transfer::timeout,Transfer::failed})
        for (int status : {0,199,200,299,300,500}) {
            auto reply = http_response(true,result,status,{1,2,3});
            std::cout << static_cast<int>(reply.outcome) << ' ' << reply.status.value_or(-1) << ' ' << reply.body.size() << '\n';
        }
}
