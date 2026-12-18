#include <ktmcore/gameplay/route.hpp>
#include "../test_support.hpp"

using namespace ktmcore::gameplay;

int main() {
    using Path = Route::Path;
    std::vector<std::uint8_t> cells(25,1);
    Route grid(cells,5);
    require(Route::from_key(Route::key({65535,40000})) == Point{65535,40000}, "unsigned halves");
    require(grid.find({0,0},{0,0}) == Path{{0,0}}, "same point");
    require(grid.find({0,0},{4,4}) == Path{{0,0},{4,4}}, "straight line");
    require(grid.find({-1,0},{4,4}).empty() && Route(cells,4).find({0,0},{1,1}).empty(), "bounds");
    cells[1] = 0;
    require(!grid.cost({0,1}) && grid.cost({1,0}), "x major");
    require(grid.barrier({0,0},{2,2}) && !grid.crosses({0,0},{2,2}), "corner vs raster");
    require(grid.find({0,0},{0,1}).empty(), "blocked goal");
    cells[5] = 0;
    grid.diagonal = false;
    require(grid.find({0,0},{1,1}).empty(), "diagonal disabled");
    grid.diagonal = true;
    require(grid.find({0,0},{1,1}) == Path{{0,0},{1,1}}, "diagonal allowed");
    grid.limit = 0;
    require(grid.find({0,0},{4,4}).empty(), "expansion budget");
    grid.configure_scene();
    grid.debug_steps = true;
    grid.visit = [&](RouteVisit e) {
        require(!grid.stopped(), "visit during search");
        if (e.kind == 4) grid.cancel();
    };
    require(grid.find({0,0},{4,4}).empty() && grid.stopped(), "cancel at next iteration");
    grid.debug_steps = false;
    grid.debug_path = true;
    Path visited;
    grid.visit = [&](RouteVisit e) { if (e.kind == 32) visited.push_back(e.cell); };
    auto path = grid.find({0,0},{4,4});
    require(!path.empty() && visited.size() == 5 && visited.front() == Point{4,4}, "reverse debug");
    require(grid.smooth(path) == Path{{0,0},{4,4}}, "second pass");
    cells[12] = 0;
    require(grid.smooth(grid.find({0,0},{4,4})).size() > 2, "detour");
}
