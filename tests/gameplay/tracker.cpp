#include <ktmcore/gameplay/tracker.hpp>
#include "../test_support.hpp"
using namespace ktmcore::gameplay;
int main() {
    Tracker t;
    t.maps[4] = "A";
    t.groups[-2] = {"B",{4}};
    t.names[2] = "C";
    Task row;
    row.id = 81;
    row.destination_map = -2;
    row.destination = 2;
    row.target_position = "-1|-1";
    row.kind = 4;
    MapPoints markers;
    markers.add(LandmarkKind::npc,{2,"C",{161,232}});
    auto action = t.describe(row,false,4,markers);
    require(action.goal.point == Position{160,220} && action.goal.region == 4, "resolve local NPC grid");
    row.kind = 6;
    require(t.describe(row,true,4,markers).goal.local_only, "receive item in scene");
    row.kind = 3;
    row.target_map = 4;
    require(t.describe(row,false,4,markers).goal.type == Goal::map, "vendor absent");
    row.kind = 0;
    Tasks tasks;
    tasks.start(std::array{row},std::array{ActiveTask{1,81},ActiveTask{2,90}},{});
    auto entries = t.build(tasks,1,4,markers);
    require(entries.front().title == "Unknow Task" && entries.back().done, "tracker order");
}
