#include <ktmcore/gameplay/feedback.hpp>
#include "../test_support.hpp"
using namespace ktmcore::gameplay;

int main() {
    Hits hits;
    hits.queue({5,1,0,true,false,false,true},{});
    hits.queue({5,5,783,true,false,false,true},{});
    auto& rows = hits.advance(0,{},{},{},{},{{5,{3,7}}});
    require(rows.size() == 1 && rows[0].text == "Né" && rows[0].point == Position{3,7}, "fallen");
    require(hits.advance(99,{}).size() == 1, "spacing");
    hits.advance(100,{},{},{},{{5,{1,2}}});
    require(rows.size() == 2 && rows[1].point == Position{1,2} && rows[1].size == 46, "late read");
    hits.clear();
    for (int i = 0; i < 501; ++i) hits.queue({i,4,32,true},{});
    hits.queue({501,5,64,true},{});
    require(hits.advance(0,{}).size() == 501, "independent styles");
    hits.queue({999,4,32,true},{});
    require(hits.advance(1500,{}).empty(), "admission before expiry");
    hits.queue({999,4,32,true},{});
    require(hits.advance(1599,{}).empty() && hits.advance(1600,{}).size() == 1, "dropped slot");
    EffectState e;
    require(e.sample(2,true,.6) == 0 && e.sample(2,true,.6) == 1, "timed frames");
    require(e.sample(2,true,.6) == 1 && e.sample(2,true,.6) == 0, "extra yield");
    require(!e.attached(.2,true,.5f) && !e.attached(.1,false,1), "hidden delay");
    require(e.attached(.1,false,.25f) && !e.age && e.slot == -1, "restart");
    auto frame = e.frame({20,70},13,0,true);
    require(frame.tint == Color{1,1,1,.25f} && frame.sort_point({}).y < -70, "ground sort");
    e.terrain({0,0},.2,std::array<std::uint8_t,1>{3},1);
    require(e.alpha == .5f, "terrain bit");
}
