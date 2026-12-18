#include <ktmcore/gameplay/graph.hpp>

#include <algorithm>
#include <limits>
#include <unordered_set>

namespace ktmcore::gameplay {
namespace {
constexpr auto infinity = std::numeric_limits<std::int32_t>::max();
}

std::int32_t MapPriority::weight(MapId id) const {
    auto it = weights_.find(id);
    return it == weights_.end() ? infinity : it->second;
}

bool MapPriority::before(MapId a, MapId b) const {
    return descending_ ? weight(a) >= weight(b) : weight(a) <= weight(b);
}

void MapPriority::place(std::size_t index, MapId id) {
    heap_[index] = id;
    index_[id] = index;
}

bool MapPriority::append(MapId id, std::int32_t value) {
    if (!index_.emplace(id, heap_.size()).second) return false;
    heap_.push_back(id);
    return update(id, value);
}

bool MapPriority::update(MapId id, std::int32_t value) {
    auto it = index_.find(id);
    if (it == index_.end()) return false;
    auto i = it->second;
    weights_[id] = value;
    while (i > 0) {
        auto parent = (i - 1) / 2;
        if (!before(id, heap_[parent])) break;
        place(i, heap_[parent]);
        i = parent;
    }
    place(i, id);
    return true;
}

std::optional<MapId> MapPriority::at(std::size_t index) const {
    if (index >= heap_.size()) return std::nullopt;
    return heap_[index];
}

std::optional<MapId> MapPriority::pop() {
    if (heap_.empty()) return std::nullopt;
    auto first = heap_.front();
    auto last = heap_.back();
    index_.erase(first);
    heap_.pop_back();
    // Distances remain available for selecting the nearest goal.
    if (!heap_.empty()) {
        std::size_t i = 0;
        while (2*i + 1 < heap_.size()) {
            auto child = 2*i + 1;
            if (child + 1 < heap_.size() && before(heap_[child + 1], heap_[child])) ++child;
            if (!before(heap_[child], last)) break;
            place(i, heap_[child]);
            i = child;
        }
        place(i, last);
    }
    return first;
}

bool MapGraph::add(MapId from, MapId to, std::int32_t weight) {
    if (from < 0 || to < 0 || weight < 0) return false;
    for (MapId id : {from, to}) {
        if (links_.try_emplace(id).second) order_.push_back(id);
    }
    links_[from].push_back({to, weight});
    return true;
}

std::vector<MapId> MapGraph::path(MapId start, std::span<const MapId> goals, bool linear) const {
    if (!links_.contains(start) || goals.empty()) return {};
    MapPriority queue;
    std::unordered_set<MapId> visited;
    std::unordered_map<MapId, MapId> parent;
    for (auto id : order_) queue.append(id, id == start ? 0 : infinity);
    auto closest = [&](std::span<const MapId> ids, bool skip_visited) {
        MapId best = -1;
        auto distance = infinity;
        for (auto id : ids) {
            if (skip_visited && visited.contains(id)) continue;
            if (queue.weight(id) < distance) {
                distance = queue.weight(id);
                best = id;
            }
        }
        return best;
    };
    while (true) {
        auto current = linear ? closest(order_, true) : queue.pop().value_or(-1);
        if (current < 0 || queue.weight(current) == infinity) break;
        if (linear) visited.insert(current);
        if (goals.size() == 1 && current == goals.front()) break;
        for (auto edge : links_.at(current)) {
            auto cost = std::int64_t(queue.weight(current)) + edge.cost;
            if (cost < queue.weight(edge.to)) {
                parent[edge.to] = current;
                queue.update(edge.to, static_cast<std::int32_t>(cost));
            }
        }
    }
    std::vector<MapId> result;
    for (auto id = closest(goals, false); id != -1; ) {
        result.push_back(id);
        auto it = parent.find(id);
        id = it == parent.end() ? -1 : it->second;
    }
    std::reverse(result.begin(), result.end());
    return result;
}
} // namespace ktmcore::gameplay
