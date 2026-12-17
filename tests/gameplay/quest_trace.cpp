#include <ktmcore/gameplay/quest_trace.hpp>
#include "../test_support.hpp"
using namespace ktmcore::gameplay;
int main() {
    QuestTrace t;
    t.player = 7;
    require(t.follow(258,59,{},0).empty(), "opt-in only");
    t.configure("?ktmMonsterTraceRole=2147483648&ktmMonsterTraceRole=7&ktmMonsterTraceCase=115");
    t.configure("?ktmMonsterTraceRole=8");
    t.utc_stamp = [] { return "2026-01-01T01:02:03.004"; };
    int count = 0;
    t.sink = [&](const std::string&){ ++count; };
    require(t.follow(268,59,{},1).empty() && t.watching(74,1) == 367, "arm before map entry");
    require(t.destination(367,74,{11,7},2) ==
            "[KTM115] 2026-01-01T01:02:03.004Z client role=7 map=74 destination x=11 y=7", "line");
    require(!t.target(268,74,9,{},3).empty() && t.target(268,74,9,{},4).empty(), "deduplicate");
    require(t.target(268,74,-1,{},5).ends_with("target none"), "lost target");
    t.player = 8;
    require(!t.watching(74,6), "other role");
    t.player = 7;
    require(t.watching(74,180000) && !t.watching(74,180001) && count == 3, "expiry");
    require(t.role() == 7, "traced role");
    QuestTrace off;
    off.configure("?ktmMonsterTraceRole=0&ktmMonsterTraceRole=x");
    require(off.role() == 0, "tracing off");
}
