#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <unordered_map>
#include <vector>

namespace ktmcore::gameplay {

using MapId = std::int32_t;

// Indexed queue for the inter-map search. Equal weights bubble up and
// the right child wins a tie on removal (unlike the cell pathfinder).
class MapPriority {
public:
    explicit MapPriority(bool descending = false) : descending_(descending) {}
    bool append(MapId id, std::int32_t weight);
    bool update(MapId id, std::int32_t weight);
    [[nodiscard]] std::optional<MapId> at(std::size_t index) const;
    [[nodiscard]] std::optional<MapId> pop();
    [[nodiscard]] std::int32_t weight(MapId id) const;

private:
    bool before(MapId a, MapId b) const;
    void place(std::size_t index, MapId id);
    bool descending_;
    std::vector<MapId> heap_;
    std::unordered_map<MapId, std::size_t> index_;
    std::unordered_map<MapId, std::int32_t> weights_;
};

class MapGraph {
public:
    bool add(MapId from, MapId to, std::int32_t weight);
    [[nodiscard]] std::vector<MapId> path(MapId start, std::span<const MapId> goals,
                                          bool linear = false) const;

private:
    struct Edge { MapId to; std::int32_t cost; };
    std::vector<MapId> order_;
    std::unordered_map<MapId, std::vector<Edge>> links_;
};
} // namespace ktmcore::gameplay
