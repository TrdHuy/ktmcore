#include <ktmcore/protocol/welfare_tabs.hpp>
#include "test_support.hpp"
#include <iostream>

using namespace ktmcore::protocol;
int main(int argc, char**) {
    WelfareBook tabs;
    require(tabs.open(541,1)=="1" && !tabs.open(541,1) && !tabs.open(1000,1), "open once");
    require(tabs.open(543,1)=="1" && tabs.open(850,1)=="1","more tabs");
    auto online = tabs.receive(541);
    require(online && tabs.waiting()==850,"out-of-order reply");
    online->daily(true,true,301,0,"",{{1,300,"1,2"}},100);
    tabs.publish(541,true);
    auto weekly = tabs.receive(543);
    require(weekly != nullptr,"weekly");
    weekly->daily(false,true,2,0,"",{{1,1,"2,3"}},100);
    tabs.publish(543,true);
    require(tabs.receive(850) && tabs.replied()==850 && !tabs.waiting(),"received");
    tabs.publish(850,false);
    auto frame = tabs.snapshot(100,-1);
    require(frame.updates.size()==3 && frame.kind == 850 && frame.updates.back().empty_month,"empty month");
    require(tabs.snapshot(100,-1).updates.empty(),"drained");
    for (auto code : {542,544}) {
        require(tabs.receive(code)->roll("0:1:1:301:4,1",200),"hidden roll");
        tabs.publish(code,true);
    }
    for (auto time : {200,7199,7200,8000}) {
        frame = tabs.snapshot(time,-1);
        if (argc > 1) std::cout << time << ' ' << frame.kind << ' ' << frame.updates.size() << '\n';
        require(frame.updates.size() == ((time==200 || time==7200)?2:0),"coalesced rolls");
    }
    require(tabs.receive(541),"reload");
    tabs.publish(541,false);
    require(!tabs.receive(543) && tabs.snapshot(9000,-1).dismiss && !tabs.replied(),"dismissal resets");
    require(tabs.open(637,1) && tabs.receive(637),"bonuses");
    tabs.publish(637,true,true);
    require(tabs.snapshot(9001,-1).dismiss,"invalid summary");
}
