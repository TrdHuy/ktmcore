#include <ktmcore/gameplay/combat_state.hpp>
#include "../test_support.hpp"
using namespace ktmcore::gameplay;
int main() {
    SkillTiming timing;
    timing.update(100,0);
    timing.confirm({9,true},1000);
    require(timing.action_end == 1100 && !timing.ready(1199) && timing.ready(1200), "physical");
    timing.update(100,0,false);
    require(!timing.ready(1200) && timing.action_end == 1100, "re-evaluate route only");
    timing.confirm({9,true,4,true},1800);
    require(timing.action_end == 2500 && !timing.ready(1899) && timing.ready(1900), "fixed");
    timing.confirm({11,true,4,true},1900);
    require(timing.action_end == 2100, "independent");
    Motion m;
    Conditions c;
    m.path.push_back({10,10});
    c.change(9,1,.5,{},{},m);
    require(m.path.empty() && c.action_allowed() && !c.move_allowed(), "root");
    c.advance(.5);
    c.change(13,1,.2,{},{},m);
    require(!c.action_allowed() && !c.steer_allowed() && c.move_allowed(), "confusion");
    auto flight = c.change(14,1,2,{10,20},{},m);
    require(flight && flight->dragged && flight->blink && flight->duration == 2, "shove");
    c.change(14,1,0,{},{},m);
    require(c.move_allowed(), "zero refresh");
    c.change(4,1,3,{},{},m);
    c.change(5,1,3,{},{},m);
    auto tint = c.tint(.5f);
    c.remove(4);
    c.change(21,1,3,{},{},m);
    require(c.tint(.5f) == tint && tint.a == .5f, "slot reuse preserves color order");
    c.advance(3);
    c.change(6,1,1,{},{},m);
    c.change(21,1,1,{},{},m);
    c.refresh(.75,false);
    require(c.elapsed(21)==0 && c.elapsed(-1)==0 && c.elapsed(26)==0,"unscheduled and invalid keys");
    require(!c.stunned() && !c.move_allowed() && c.tint()==Color{},"permission precedes display");
    c.refresh(.5,true);
    require(c.elapsed(21)==.5f,"owner turn only");
    require(c.stunned() && c.tint()!=Color{},"advance status by one scheduled delta");
    c.remove(6);
    c.remove(21);
    c.refresh(.1,false);
    require(c.move_allowed() && c.stunned() && c.tint()!=Color{},"pending visual update");
    c.refresh(.1,true);
    require(!c.stunned(),"release on owner turn");
    require(c.tint() == Color{} && c.action_allowed(), "expiry");
}
