#pragma once

#include <ktmcore/gameplay/coordinates.hpp>
#include <ktmcore/gameplay/graph.hpp>
#include <functional>
#include <map>
#include <string_view>

namespace ktmcore::gameplay {

struct Journey {
    Position origin{}, target{};
    std::optional<std::vector<Position>> path;
};

// Only the terrain adapter knows map resources and collision layers.
struct Navigation {
    std::function<bool(Position)> walkable;
    std::function<Journey(Position,Position,Position)> journey;
    std::function<Journey(Position,Position)> joystick_route;
};

struct Link {
    MapId from{}, to{};
    Point position{}, arrival{};
    std::int32_t weight{};
    bool operator==(const Link&) const = default;
};

struct TravelData {
    using Sets = std::vector<std::size_t>;
    std::unordered_map<std::int32_t, Sets> items;
    std::vector<std::vector<Link>> sets;
    std::vector<Link> common;
};

class Travel {
public:
    enum class Action { walk, wait, retry, stop, npc, item };
    explicit Travel(TravelData data);
    static Action action(const Link& link, Position hero);
    static Action wait_action(double now, double deadline, bool retried);
    bool has_item(std::int32_t item) const;
    void prepare(std::int32_t item);
    const std::vector<MapId>& find(std::int32_t item, MapId start, std::span<const MapId> goals);
    std::optional<Link> edge(MapId from, MapId to, Position hero);
    std::int32_t selected() const { return selected_; }
    const std::vector<MapId>& current() const { return current_; }

private:
    struct Network {
        MapGraph graph;
        std::unordered_map<MapId, std::vector<Link>> outgoing;
        void add(const std::vector<Link>& links);
    };
    TravelData data_;
    std::map<TravelData::Sets,Network> cache_;
    std::int32_t selected_ = -1;
    std::vector<MapId> current_;
    Network& network();
};

struct TripResult {
    enum class Kind { idle, warning, npc, destination, step, walk, transfer };
    Kind kind = Kind::idle;
    Position point{};
    std::int32_t npc{}, item = -1;
    MapId goal = -1;
    bool use_npc{};
    std::string warning{};
};

class Itinerary {
public:
    std::vector<MapId> path;
    std::int32_t npc{};
    std::optional<Position> target;
    std::uint32_t attempt{};
    std::optional<Link> portal;
    bool retried{}, loading{}, advancing{};
    double deadline{}, poll{}, entry_deadline{}, transfer_deadline{};
    MapId waiting_map = -1, region = -1;
    std::int32_t entry_role{};
    std::uint64_t route_id{}, sequence{};
    Position leader{};
    std::function<void(const Itinerary&,std::string_view,double)> diagnostics;

    void stop(double now = 0);
    TripResult start(Travel& graph, std::span<const std::int32_t> goods, MapId here,
                     std::span<const MapId> goals, std::int32_t wanted, double now = 0);
    std::vector<Position> entry_path(Travel& graph, const Navigation& terrain,
                                     MapId here, Position hero) const;
    void entering(double now, std::int32_t role = 0);
    void entered(double now, std::int32_t role = 0);
    std::uint32_t request_id(MapId here, MapId goal) const;
    void rejected(MapId here, MapId goal, std::uint32_t id, double now);
    TripResult tick(Travel& graph, bool selected_item_available, MapId here,
                    Position hero, bool busy, double now);

private:
    void trace(std::string_view event, double now);
    void clear_portal(double now);
    TripResult fail(std::string message, double now);
};
} // namespace ktmcore::gameplay
