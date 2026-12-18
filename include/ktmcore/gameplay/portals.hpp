#pragma once
#include <ktmcore/gameplay/coordinates.hpp>
#include <ktmcore/gameplay/graph.hpp>
#include <deque>
#include <span>
#include <unordered_set>

namespace ktmcore::gameplay {

struct Portal {
    int id{};
    std::string name;
    Position position;
    MapId destination{};
    int key{};
    Point exit;
    double radius{};
};
struct MapInfo { std::string type; int level{}; };
using MapCatalog = std::unordered_map<MapId, MapInfo>;
struct Gate {
    Portal portal;
    int type{}, level{};
    std::string resource = "passerby164";
};
struct GateEvent {
    std::string warning;
    int key{};
    MapId map{};
    Point exit{};
    double distance{}, radius{};
};

class Gates {
public:
    static std::optional<Gate> describe(const Portal& row, const MapCatalog& maps);
    std::optional<GateEvent> poll(double dt, Position hero, int level,
                                  std::span<const Portal> portals, const MapCatalog& maps);
private:
    double timer_{};
    std::unordered_set<int> warned_;
};

struct PortalVisual {
    int slot{};
    float depth{}, alpha = 1;
    double phase = -1;
};
class Portals {
public:
    void reset(bool playing, std::span<const Portal> points, const MapCatalog* maps, std::int64_t now);
    void tick(std::int64_t now, std::span<const std::uint8_t> zones, int side);
    const std::vector<Portal>& active() const { return active_; }
    const std::vector<PortalVisual>& units() const { return units_; }
private:
    std::deque<int> idle_{0,1,2};
    int allocated_ = 3;
    std::vector<Portal> active_;
    std::vector<PortalVisual> units_;
    std::int64_t started_{}, next_sample_{};
};

struct Mark { Position top_left, size; };
class ObstacleMarks {
public:
    bool local = true;
    void enable(bool value);
    void update(double dt, Position leader, Point server, Point extent, Point cell,
                std::span<const std::uint8_t> grid);
    std::vector<Mark> rectangles(Position leader, Position origin) const;
    struct Slot { Point index; Position offset, size; };
    [[nodiscard]] std::span<const Slot> slots() const noexcept { return slots_; }
private:
    bool enabled_{};
    double retry_{};
    std::vector<Slot> slots_;
};
} // namespace ktmcore::gameplay
