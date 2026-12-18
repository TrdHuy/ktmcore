#include <ktmcore/gameplay/geometry.hpp>
#include "../test_support.hpp"

using namespace ktmcore::gameplay;
using namespace ktmcore::gameplay::geometry;

int main() {
    require(axis(0) == Position{0,-1} && axis(6) == Position{1,0}, "world axes");
    require(octant(22.5) == 5 && sector(123.72) == 12, "direction edges");
    require(turn_steps(4,0) == std::vector<int>{3,2,1,0}, "half-turn west");
    require(turn_steps(0,4) == std::vector<int>{1,2,3,4}, "half-turn east");
    require(unit({0,0}) == Position{} && move({},0,7) == Position{0,-7}, "offset");
    require(std::isnan(from_end({},{},1).x), "undefined direction");
    require(std::abs(sweep({1,0},{0,-1})-270) < 1e-6, "clockwise sweep");
    require(in_half({1,0},{},{1,0},1) && !in_half({-1,0},{},{1,0},1), "circle");
    require(in_triangle({2,-1},{0,0},{1,0},{0,1}), "original product sign");
    require(side({2,0},{0,0},{1,0}) == 1, "beyond endpoint");
    auto vertical = line({1,2},{0,1});
    require(on_line({1,3},vertical) && distance_to_line({4,3},vertical) == 3, "vertical");
    require(projection({5,3},vertical) == Position{1,3}, "foot");
    require(line_pair({1,2},vertical,5)[1] == Position{1,-3}, "second vertical");
    require(subtract_points({1,2},{3,4}) == Point{4,6}, "legacy subtraction");
    require(line_text({-0.f,2.5f,3}) == "-0x + 2.5y + 3 = 0" && size_text({2,3}) == "(2 x 3)", "text");
}
