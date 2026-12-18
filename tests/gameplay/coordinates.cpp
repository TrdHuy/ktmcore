#include <ktmcore/gameplay/coordinates.hpp>
#include "../test_support.hpp"

using namespace ktmcore::gameplay;

int main() {
    require(Point::unpack(-1) == Point{65535, -1}, "unsigned low, signed high");
    require(Point{7, 3}.hash() == 4, "xor hash");
    require(Position{-1.5f,2.5f}.nearest() == Point{-2,2}, "half to even");
    require(Position{-2.5f,3.5f}.nearest() == Point{-2,4}, "negative half");
    require(Position{-1.7f,1.7f}.ceiling() == Point{-1,2}, "ceil");
    require(Position{-1.7f,1.7f}.truncate() == Point{-1,1}, "truncate");
    require(!Position{0x1p31f,0}.nearest() && Position{-0x1p31f,0}.fits(), "checked conversion");
    require(!Position{NAN,0}.truncate() && !Position{0,INFINITY}.ceiling(), "finite");
    require(approach({0,0},{100,0}) == Point{55,0}, "interaction margin");
    CameraFollow camera;
    require(camera.advance({1,2}, 0) == Position{1,2}, "initial snap");
    require(camera.advance({4,5}, 0) == Position{1,2}, "paused");
    require(camera.advance({4,5}, 0.01).x > 1, "moving");
    camera.reset();
    require(!camera.tracking && camera.velocity == Position{}, "reset");
    require(camera.advance({8,9}, 0.1, false) == Position{8,9} && !camera.tracking, "disabled");
    MapPoints points;
    using enum LandmarkKind;
    points.add(npc, {4,"first",{1,2}});
    points.add(npc, {4,"second",{3,4}});
    points.add(gather, {4,"other",{5,6}});
    require(points.rows(npc).size() == 2 && points.rows(npc).front().label == "first", "labels");
    require(points.lookup(npc,4) == Position{3,4} && !points.lookup(monster,4), "last by kind");
    require(points.lookup(gather,4) == Position{5,6}, "independent layers");
}
