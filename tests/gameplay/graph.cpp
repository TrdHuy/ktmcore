#include <ktmcore/gameplay/graph.hpp>
#include "../test_support.hpp"

using namespace ktmcore::gameplay;

int main() {
    for (bool reverse : {false, true}) {
        MapPriority q(reverse);
        require(!q.at(0) && !q.pop() && !q.update(9, 0), "empty queue");
        for (auto id : {1,2,3,4,5}) require(q.append(id, 1), "insert");
        require(!q.append(3, 2) && q.at(0) == 5 && q.at(2) == 2, "tie rises");
        require(q.pop() == 5 && q.pop() == 2, "right child wins");
        require(q.update(1, reverse ? 2 : 0) && q.pop() == 1, "reprioritize");
        require(!q.update(1, 1) && q.weight(1) == (reverse ? 2 : 0), "keep final cost");
    }
    MapGraph graph;
    using Path = std::vector<MapId>;
    require(graph.path(1, Path{1}).empty(), "unknown start");
    require(!graph.add(1, -1, 1) && !graph.add(1, 2, -1), "invalid inputs");
    graph.add(1,2,1);
    graph.add(1,3,1);
    graph.add(2,4,1);
    graph.add(3,4,1);
    graph.add(4,1,0);
    graph.add(5,6,7);
    require(graph.path(1, Path{4}) == Path{1,3,4}, "heap tie");
    require(graph.path(1, Path{4}, true) == Path{1,2,4}, "linear tie");
    for (bool linear : {false, true}) {
        require(graph.path(1, Path{3,2}, linear) == Path{1,3}, "first equally near goal");
        require(graph.path(1, Path{9,1}, linear) == Path{1}, "already at goal");
        require(graph.path(1, Path{5,6}, linear).empty(), "disconnected goal");
        require(graph.path(1, {}, linear).empty(), "no goal");
    }
    graph.add(1,4,1);
    require(graph.path(1, Path{4}) == Path{1,4}, "direct path");
}
