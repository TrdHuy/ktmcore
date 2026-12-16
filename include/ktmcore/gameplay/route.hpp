#pragma once
#include <ktmcore/gameplay/coordinates.hpp>
#include <functional>
#include <span>

namespace ktmcore::gameplay {

struct RouteVisit {
    Point source, cell;
    std::int32_t kind;
    std::int64_t total = -1, distance = -1;
};

// A view over a square x-major collision mask. The caller owns both spans
// and must keep them alive throughout a search.
class Route {
public:
    using Path = std::vector<Point>;
    Route(std::span<const std::uint8_t> cells, std::int32_t side) : cells_(cells), side_(side) {}
    bool diagonal = true, heavy = false, turns = false, reopen = true, tie = false;
    std::int32_t estimate = 2, formula = 3, limit = 2000;
    std::span<const std::int32_t> penalty{};
    std::int32_t maximum = 0;
    bool enabled = false, debug_steps = false, debug_path = false;
    std::function<void(RouteVisit)> visit;

    void configure_scene();
    static std::int32_t key(Point p);
    static Point from_key(std::int32_t code);
    bool inside(Point p) const;
    std::int32_t cost(Point p) const;
    void cancel() { cancelled_ = true; }
    bool stopped() const { return stopped_; }
    Path find(Point start, Point goal);
    bool barrier(Point a, Point b) const;
    Path simplify(Path path) const;
    bool crosses(Point start, Point goal) const;
    Path smooth(std::span<const Point> path) const;

private:
    std::span<const std::uint8_t> cells_;
    std::int32_t side_;
    bool stopped_ = true, cancelled_ = false;
    std::size_t index(Point p) const;
    std::int64_t heuristic(Point p, Point goal) const;
};
} // namespace ktmcore::gameplay
