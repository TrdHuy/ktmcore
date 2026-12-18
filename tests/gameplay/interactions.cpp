#include <ktmcore/gameplay/interactions.hpp>
#include "../test_support.hpp"
using namespace ktmcore::gameplay;

int main() {
    QuestResident quest;
    std::array units{Resident{41,3,{85,0},"A"},Resident{42,3,{90,0},"B"}};
    require(quest.lookup({},3,{},5,true,0).wait, "wait for load");
    require(quest.interrupted({},6) && quest.interrupted(Position{2,3},5), "interrupted");
    require(quest.lookup(units,3,{},5,true,99).wait, "poll interval");
    auto walk = quest.lookup(units,3,{},5,true,100);
    require(walk.approach == 41 && walk.goal == Position{40,0}, "approach");
    quest.resume(41,5,*walk.goal);
    units[1].point = {40,0};
    require(quest.lookup(units,3,*walk.goal,5,true,101).npc == 41, "same target");
    quest.lookup({},3,{},5,true,102);
    require(!quest.lookup({},3,{},5,true,3102).warning.empty(), "timeout");
    NpcShortcut shortcut;
    Navigation terrain;
    terrain.walkable = [](Position) { return true; };
    InteractionState scene;
    scene.units = units;
    scene.playing = scene.online = scene.alive = scene.steer_allowed = true;
    scene.ready_to_move = scene.action_allowed = true;
    shortcut.step(scene,terrain,0,0);
    require(shortcut.target->id == 42, "shortcut label");
    units[1].point = {90,0};
    auto request = shortcut.step(scene,terrain,1000,42);
    require(request.walk == Position{45,0} && shortcut.target->id == 41, "tap previous label");
    shortcut.walked(42,*request.walk);
    scene.intent.x = 1;
    require(!shortcut.step(scene,terrain,1200,0).npc && !shortcut.approaching, "manual take-over");
    Gathering gather;
    gather.begin_quest(0);
    gather.update({1,1,0,"test"},.1);
    require(gather.tick(500,3,{60,0},units,false,terrain).collect == 41, "pending click");
    require(!gather.tick(1499,3,{60,0},units,false,terrain).collect, "post-click delay");
    gather.clear();
    require(gather.update({1,1,1,"test"},.01)->percent == 100 && !gather.update({},0), "progress");
    // Seventeen near-equal distances: List.Sort picks the 60.0 point, where
    // a linear nearest scan would keep the earlier 60.1 point.
    const double crowd[] = {61.9,62.2,62.4,62.8,62.2,62.8,60.1,61.4,62.8,61.9,62.7,60.3,61.4,60.7,61.6,61.7,60.0};
    std::vector<Resident> ring;
    for (int i = 0; i < 17; ++i) ring.push_back({100+i,5,{float(crowd[i]),0},""});
    Gathering many;
    many.next_click = 1;
    auto pick = many.tick(10,5,{0,0},ring,false,terrain);
    require(pick.walk && many.approach == 116, "reference sort order");
    // The label scan sees only displayed residents; a click reaches any.
    NpcShortcut shown;
    InteractionState partial = scene;
    partial.intent = {};
    partial.labels = std::span<const Resident>(units.data()+1,1);
    shown.step(partial,terrain,0,0);
    require(shown.target->id == 42, "displayed labels only");
    partial.labels = std::span<const Resident>();
    shown.step(partial,terrain,1000,0);
    require(!shown.target, "no label displayed");
    shown.approaching = 41;
    shown.destination = {};
    require(shown.step(partial,terrain,1100,0).selected == 41, "resume an undisplayed resident");
}
