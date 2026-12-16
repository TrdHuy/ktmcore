#include <ktmcore/gameplay/travel.hpp>
#include "../test_support.hpp"

using namespace ktmcore::gameplay;
using Kind = TripResult::Kind;
using Action = Travel::Action;

int main() {
    TravelData data;
    data.items[12] = data.items[10] = {0};
    data.sets = {{{1,3,{-1,-1},{},1}}};
    data.common = {{1,2,{30,50},{},100}, {1,2,{70,50},{},100}, {2,3,{0,0},{},10}};
    Travel travel(data);
    require(travel.edge(1,2,{50,50})->position.x == 30, "first on tie");
    require(travel.edge(1,2,{51,50})->position.x == 70, "closest edge");
    require(Travel::action(data.common[2],{40,0}) == Action::npc, "NPC boundary");
    require(Travel::action(data.common[2],{41,0}) == Action::walk, "outside range");
    Itinerary t;
    std::vector<MapId> goods{17,12,10}, goals{3};
    t.start(travel,goods,1,goals,72);
    require(travel.selected() == 12 && t.path.size() == 2, "first matching item");
    auto item = t.tick(travel,true,1,{},false,0);
    require(item.kind == Kind::transfer && item.item == 12 && !item.use_npc, "remote transfer");
    require(t.tick(travel,true,1,{},false,12).kind == Kind::warning, "transfer timeout");
    t.start(travel,goods,1,goals,72);
    auto warning = t.tick(travel,false,1,{},false,0);
    require(warning.kind == Kind::warning && t.path.size() == 3, "expired pass");
    Navigation terrain;
    terrain.walkable = [](Position) { return true; };
    terrain.journey = [](Position a,Position b,Position) {
        return Journey{a,b,std::vector<Position>{a,b}};
    };
    require(t.entry_path(travel,terrain,1,{}).size() == 2 && t.poll == 1 && !t.portal, "look ahead");
    t.attempt = UINT32_MAX;
    t.tick(travel,false,1,{30,50},false,1);
    require(t.request_id(1,2) == 1 && !t.request_id(2,1), "attempt wrap");
    t.rejected(1,2,2,1);
    require(t.deadline == 7, "stale rejection");
    t.rejected(1,2,1,1);
    require(t.deadline == 3 && t.tick(travel,false,1,{30,50},false,3).kind == Kind::step, "retry");
    t.rejected(1,2,1,4);
    require(t.deadline == 9 && t.tick(travel,false,1,{},false,9).kind == Kind::warning, "stop");
    t.start(travel,{},1,goals,72);
    t.entering(1,32);
    t.entered(2,17);
    require(t.loading, "wrong role");
    t.entered(3,32);
    require(t.tick(travel,false,2,{},false,3).kind == Kind::idle, "entry delay");
    require(t.tick(travel,false,2,{},false,4).use_npc, "transfer via NPC");
    require(t.tick(travel,false,3,{},false,5).npc == 72 && t.path.empty(), "complete");
    t.start(travel,{},1,goals,72);
    t.entering(9);
    require(t.tick(travel,false,1,{},true,21).kind == Kind::warning && t.path.empty(), "entry timeout");
}
