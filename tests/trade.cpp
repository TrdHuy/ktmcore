#include <ktmcore/protocol/trade.hpp>
#include <ktmcore/session/conversion.hpp>
#include "test_support.hpp"
#include <iostream>

using namespace ktmcore::protocol;
using namespace ktmcore::session;

int main(int argc, char**) {
    Trade state;
    require(!state.invite(1,2,false) && state.invite(1,2,true) == "1:2:1:-1", "nearby");
    require(state.ticket() == -1 && state.answer(1,2,7,true) == "1:2:3:7" && state.ticket() == 7, "accept");
    state.receive("7:1:3:3",1,{2,3});
    require(state.partner() == -1, "wrong peer");
    state.receive("7:1:2:3",1,{2,3});
    require(state.partner() == 2, "matched");
    state.receive("8:1:3:3",1,{2,3});
    require(!state.update(1,{8,1,2,{},{}}) && !state.update(1,{7,1,3,{},{}}), "ignore replays");
    require(state.update(1,{0,1,2,{},{}}) && state.snapshot(1)->valid, "external ticket");
    require(state.change(1,{9,7}) == "1:2:9:7" && !state.change(1,{9,7}), "once");
    require(state.update(1,{7,2,1,{2,{},1},{3,{},1}}) && state.snapshot(1)->ready, "both locked");
    require(state.change(1,{11,7}) == "1:2:11:7" && !state.change(1,{11,7}), "complete once");
    Conversion route;
    auto target = route.target("1:7:0:4:0:1",1,true);
    require(target && target->restore && target->x == 0 && !route.target("1:8:3:4:0:1",1,true), "single target");
    require(route.leave(1,state,4).dismiss && state.partner() < 0 && route.cancel() == "1:2:4:7" &&
            !route.cancel(), "one cancellation at handoff");
    require(!route.leave(1,state,-1).dismiss, "clear inactive team");
    if (argc == 1) return 0;
    for (auto text : {"","1:7:0:4:0:1","1:1:2:4:-2:0","2:1:2:3:4:5","1:1:-1:3:4:0","1:1:2:3:4:2147483648"}) {
        Conversion sample;
        auto dest = sample.target(text,1,true);
        std::cout << bool(dest) << " " << (dest && dest->restore) << '\n';
    }
    for (const int action : {4,5,6,7,8,9,11}) {
        for (auto token : {7,8}) for (auto lock : {0,1}) {
            Trade sample;
            sample.receive("7:1:2:1",1,{2});
            sample.receive("7:2:1:3",1,{2});
            require(sample.update(1,{7,1,2,{0,{},lock},{0,{},1}}), "setup");
            auto value = sample.change(1,{action,token,3,5,false},4);
            std::cout << value.value_or("-") << ' ' << sample.partner() << '\n';
        }
    }
}
