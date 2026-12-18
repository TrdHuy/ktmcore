#include <ktmcore/gameplay/character_travel.hpp>
#include "../test_support.hpp"
using namespace ktmcore::gameplay;

int main() {
    Motion m;
    CharacterTravel t;
    using Trail = CharacterTravel::TrailEvent;
    std::vector<Trail> events;
    t.on_trail = [&](Trail e,double) { events.push_back(e); };
    m.held = true;
    m.path.push_back({50,50});
    require(!t.receive(Posture{2,{},0},m) && m.walking, "posture change on active path");
    require(t.receive(Flight{{400,0},1}, {}, m,true) && !m.held && m.path.empty(), "begin jump");
    require(!t.receive(Flight{{NAN,0},1}, {}, m) && t.flying, "invalid packet");
    require(t.advance({},m,.5,true) == Position{200,0} && t.lift == 150, "pause pose only");
    require(!t.sample(4,"jump"), "frame delay");
    t.advance({},m,.1,false);
    t.advance({},m,.1,false);
    require(t.sample(4,"jump") == 0 && t.action() == "Jump", "start on frame three");
    require(t.advance({},m,.3,false) == Position{400,0} && !t.trail, "arrive");
    require(events.size() == 5 && events.front() == Trail::start && events.back() == Trail::clear, "trail");
    t.receive(Flight{{40,50},1,true,true}, {}, m);
    require(t.action() == "Wound" && t.sample(2,"drag") == 0, "drag");
    require(!t.receive(Flight{{},1}, {}, m) && !t.flying, "cancel redundant flight");
    t.receive(Posture{8,{12,5},-1},m);
    require(t.advance({},m,.19,false) == Position{} && !t.seated, "delayed sit");
    require(t.advance({},m,.01,false) == Position{12,5} && m.facing == 7, "seat");
    require(t.sample(2,"sit") == 0, "sit first frame");
    t.advance({},m,.5,false);
    require(t.sample(2,"sit") == 1 && t.sample(2,"other") == 0, "replace layer");
}
