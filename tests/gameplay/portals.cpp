#include <ktmcore/gameplay/portals.hpp>
#include "../test_support.hpp"
using namespace ktmcore::gameplay;

int main() {
    MapCatalog maps{{2,{"village",40}}};
    std::vector<Portal> rows(13,Portal{1,"north",{20,40},2,99,{5,6},10});
    rows[0].id = -1;
    rows[1].destination = 999;
    Portals view;
    view.reset(true,rows,&maps,0);
    require(view.units().size() == 10 && view.active().front().destination == 2, "map filter and cap");
    std::vector<std::uint8_t> zones(16,0);
    zones[6] = 5;
    view.tick(199,zones,4);
    require(view.units()[0].depth == 0, "sample deferred");
    view.tick(200,zones,4);
    require(view.units()[0].depth == 40 && view.units()[0].alpha == .5f, "zone opacity");
    Gates gates;
    auto points = view.active();
    require(!gates.poll(1,{20,40},50,points,maps), "wait");
    require(!gates.poll(1,{30,40},50,points,maps), "server excludes boundary");
    auto warning = gates.poll(2,{29.9f,40},39,points,maps);
    require(warning && !warning->warning.empty(), "requirement");
    require(!gates.poll(2,{20,40},39,points,maps), "warn once");
    auto request = gates.poll(2,{20,40},40,points,maps);
    require(request && request->map == 2 && request->key == 99 && request->exit == Point{5,6}, "pass");
    view.reset(false,rows,&maps,900);
    require(view.units().empty(), "teardown");
    view.reset(true,rows,&maps,1000);
    require(view.units()[0].alpha == 1 && view.units()[0].phase == -1, "reset visual");
    ObstacleMarks marks;
    marks.enable(true);
    marks.update(0,{}, {},{4,4},{10,15},{});
    marks.update(.9,{}, {},{4,4},{10,15},zones);
    require(marks.rectangles({},{}).empty(), "retry delay");
    marks.update(.2,{}, {},{4,4},{10,15},zones);
    require(marks.slots().size()==9 && marks.slots()[1].index==Point{1,0}
            && marks.slots()[1].size==Position{10,15}, "expose relative obstacle slots");
    auto rectangles = marks.rectangles({},{});
    require(rectangles.size() == 9 && rectangles[1].top_left == Position{5,-7.5f}, "row major");
}
