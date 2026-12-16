#include <ktmcore/gameplay/route.hpp>

#include <algorithm>
#include <limits>

namespace ktmcore::gameplay {
namespace {
using Cost = std::int64_t;
constexpr Point steps[] = {{0,-1},{1,0},{0,1},{-1,0},{1,-1},{1,1},{-1,1},{-1,-1}};
struct Node {
    Point previous{};
    Cost score{}, distance = std::numeric_limits<Cost>::max();
    bool closed{};
};

// Duplicate entries share their latest score. Heap ties keep the original
// parent and prefer the left child. std::priority_queue does not guarantee it.
struct Frontier {
    std::unordered_map<std::int32_t, Node> nodes;
    std::vector<Point> heap;

    Node& operator[](Point cell) { return nodes[Route::key(cell)]; }
    Cost score(Point cell) const { return nodes.at(Route::key(cell)).score; }
    void push(Point p) {
        auto i = heap.size();
        heap.push_back(p);
        while (i > 0) {
            auto parent = (i - 1)/2;
            if (score(heap[parent]) <= score(p)) break;
            heap[i] = heap[parent];
            i = parent;
        }
        heap[i] = p;
    }
    Point pop() {
        auto first = heap.front();
        auto last = heap.back();
        heap.pop_back();
        if (!heap.empty()) {
            std::size_t i = 0;
            while (2*i+1 < heap.size()) {
                auto child = 2*i+1;
                if (child+1 < heap.size() && score(heap[child+1]) < score(heap[child])) ++child;
                if (score(last) <= score(heap[child])) break;
                heap[i] = heap[child];
                i = child;
            }
            heap[i] = last;
        }
        return first;
    }
};
}

void Route::configure_scene() {
    formula = 1;
    limit = std::numeric_limits<std::int32_t>::max();
    maximum = side_;
    enabled = false;
}

std::int32_t Route::key(Point p) {
    return static_cast<std::int32_t>((std::uint32_t(p.x) << 16) | std::uint32_t(p.y));
}

Point Route::from_key(std::int32_t code) { return {(code >> 16) & 65535, code & 65535}; }

bool Route::inside(Point p) const {
    return p.x >= 0 && p.y >= 0 && p.x < side_ && p.y < side_;
}

std::size_t Route::index(Point p) const { return std::size_t(p.x)*std::size_t(side_) + std::size_t(p.y); }

std::int32_t Route::cost(Point p) const {
    return inside(p) && index(p) < cells_.size() ? cells_[index(p)] : 0;
}

Cost Route::heuristic(Point p, Point goal) const {
    Cost dx = std::abs(p.x - goal.x), dy = std::abs(p.y - goal.y);
    switch (formula) {
        case 2: return estimate * std::max(dx,dy);
        case 4: {
            // The reference fast path uses the row for both terms.
            Cost row = p.y - goal.x;
            return static_cast<Cost>(estimate * std::sqrt(static_cast<double>(row*row + dy*dy)));
        }
        case 5: return Cost(estimate) * static_cast<std::int32_t>(dx*dx + dy*dy);
        case 6: return estimate * (std::max(dx,dy) + dx + dy);
        default: return estimate * (dx + dy);
    }
}

Route::Path Route::find(Point start, Point goal) {
    if (side_ <= 0 || side_ > 65536 || cells_.size() != std::uint64_t(side_)*std::uint64_t(side_) ||
        !inside(start) || !inside(goal)) return {};
    Frontier open;
    stopped_ = false;
    cancelled_ = false;
    auto report = [&](RouteVisit event) { if (visit) visit(event); };
    if (debug_steps) {
        report({{}, start, 1});
        report({{}, goal, 2});
    }
    open[start] = {start, estimate, 0};
    open.push(start);
    Cost processed = 0;
    while (!open.heap.empty() && !cancelled_) {
        const Point p = open.pop();
        auto& current = open[p];
        if (current.closed) continue;
        if (debug_steps) report({{}, p, 16});
        if (p == goal) {
            Path path;
            for (Point point = p;; point = open[point].previous) {
                path.push_back(point);
                auto& node = open[point];
                if (debug_path) report({node.previous, point, 32, node.score, node.distance});
                if (point == start) break;
            }
            stopped_ = true;
            std::reverse(path.begin(), path.end());
            return simplify(std::move(path));
        }
        if (processed > limit) break;
        for (Point step : steps) {
            bool corner = step.x && step.y;
            if (corner && !diagonal) continue;
            Point cell{p.x + step.x, p.y + step.y};
            auto weight = cost(cell);
            if (!weight) continue;
            auto& node = open[cell];
            if (!reopen && node.closed) continue;
            if (heavy && corner) weight = static_cast<std::int32_t>(weight*2.41);
            Cost next = current.distance + weight;
            bool horizontal = p.x != current.previous.x;
            if (turns && ((step.x && !horizontal) || (step.y && horizontal)))
                next += std::abs(goal.x - cell.x) + std::abs(goal.y - cell.y);
            if (enabled && penalty.size() == cells_.size()) {
                next += Cost(maximum) - std::min(penalty[index(cell)], 3);
                if (next < current.distance) continue; // invalid negative edge
            }
            if (node.distance <= next) continue;
            auto h = heuristic(cell, goal);
            if (tie) {
                Cost cross = Cost(p.x-goal.x)*(start.y-goal.y) - Cost(start.x-goal.x)*(p.y-goal.y);
                h += std::abs(cross)/1000;
            }
            node = {p, next + h, next};
            if (debug_steps) report({p, cell, 4, node.score, next});
            open.push(cell);
        }
        ++processed;
        current.closed = true;
        if (debug_steps) report({{}, p, 8, current.score, current.distance});
    }
    stopped_ = true;
    return {};
}

bool Route::barrier(Point a, Point b) const {
    if (a == b) return false;
    if (!inside(a) || !cost(b) || side_ > 65536) return true;
    auto first = Position::from(a) + Position{0.5f, 0.5f};
    bool along_x = std::abs(b.x-a.x) > std::abs(b.y-a.y);
    float slope = a.x == b.x ? 0.0f : float(a.y-b.y) / float(a.x-b.x);
    // Round the multiplication separately even on a target supporting FMA.
    volatile float offset = slope * first.x;
    float intercept = first.y - offset;
    auto low = along_x ? std::min(a.x,b.x) : std::min(a.y,b.y);
    auto high = along_x ? std::max(a.x,b.x) : std::max(a.y,b.y);
    for (auto i = low; i <= high; ++i) {
        auto sample = float(i) + (i == low ? 0.5f : 0.0f);
        Position hit;
        if (along_x) {
            volatile float rise = slope * sample;
            hit = {sample, rise + intercept};
        } else {
            hit = {a.x == b.x ? first.x : (sample - intercept)/slope, sample};
        }
        auto x = static_cast<int>(hit.x), y = static_cast<int>(hit.y);
        // Exact corner hits touch all four cells.
        for (int row = y - (hit.y == float(y)); row <= y; ++row)
            for (int col = x - (hit.x == float(x)); col <= x; ++col)
                if (!cost({col,row})) return true;
    }
    return false;
}

Route::Path Route::simplify(Path path) const {
    if (path.size() < 3) return path;
    auto heading = [](Point a, Point b) {
        return std::pair{Cost(b.x)-a.x, Cost(b.y)-a.y};
    };
    std::size_t out = 1;
    for (std::size_t i = 1; i + 1 < path.size(); ++i) {
        if (heading(path[i-1],path[i]) != heading(path[i],path[i+1]))
            path[out++] = path[i];
    }
    path[out++] = path.back();
    path.resize(out);
    auto stop = std::ssize(path) - 1;
    while (stop >= 2) {
        for (std::ptrdiff_t start = 0; start < stop - 1; ++start) {
            if (!barrier(path[stop], path[start])) {
                path.erase(path.begin()+start+1, path.begin()+stop);
                stop = start;
                break;
            }
        }
        --stop;
    }
    return path;
}

bool Route::crosses(Point p, Point goal) const {
    if (p == goal) return false;
    if (!inside(p) || !inside(goal) || side_ > 65536) return true;
    int dx = std::abs(goal.x-p.x), dy = std::abs(goal.y-p.y);
    int sx = (goal.x > p.x) - (goal.x < p.x);
    int sy = (goal.y > p.y) - (goal.y < p.y);
    auto error = dx - dy;
    while (p != goal) {
        auto twice = 2*error;
        if (twice > -dy) {
            error -= dy;
            p.x += sx;
        }
        if (twice < dx) {
            error += dx;
            p.y += sy;
        }
        if (!cost(p)) return true;
    }
    return false;
}

Route::Path Route::smooth(std::span<const Point> path) const {
    if (path.size() < 2) return {path.begin(),path.end()};
    Path result{path.front()};
    for (std::size_t i = 2; i < path.size(); ++i) {
        if (crosses(result.back(), path[i])) result.push_back(path[i-1]);
    }
    result.push_back(path.back());
    return result;
}
} // namespace ktmcore::gameplay
