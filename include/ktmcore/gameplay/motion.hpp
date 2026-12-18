#pragma once
#include <ktmcore/gameplay/travel.hpp>
#include <deque>
#include <variant>

namespace ktmcore::gameplay {

struct MovePacket {
    Point origin, target;
    std::string path;
    bool operator==(const MovePacket&) const = default;
};
struct StopPacket {
    Point stop;
    int direction{};
};
struct RemoteMove {
    Position from, to;
    std::string nodes;
    bool walk{};
};
struct RemoteStop {
    Position stop;
    int direction{};
};

class Motion {
public:
    static constexpr int follow_ms = 200;
    std::int64_t last = -1000, next_follow = 0;
    int previous = -1, final_heading = -1, facing = 0, following = -1, follow_range = 0;
    bool held{}, navigating{}, walking{}, tired{}, exhausted{}, initial{};
    std::deque<Position> path;
    std::optional<Position> marker, waypoint;
    Position origin_point{};
    double segment_time{}, segment_span{}, segment_rate{};
    using Packet = std::variant<std::monostate,MovePacket,StopPacket>;
    Packet packet, departure;

    static Position follow_point(Position pos, Position target, int speed, bool walk);
    void defer_departure(Position pos, int speed = 0);
    void release_departure();
    static Position direction(int sector);
    static int heading(Position step);
    static std::vector<int> entry_headings(std::span<const Position> points, Position origin);
    static int sector(double degrees);
    int sample(Position intent, std::int64_t now, bool locked = false);
    Position advance(const Navigation& world, Position pos, Position intent, int speed,
                     std::int64_t now, double dt, bool locked = false, bool allow_input = true);
    Position drive(const Navigation& world, Position pos, Position intent, int speed,
                   std::int64_t now, bool locked, bool allow_input);
    void stamina(int current, int maximum);
    double velocity(int speed) const;
    bool interpolating() const;
    Position integrate(Position pos, int speed, double dt);
    void cancel();
    static std::deque<Position> between(const Navigation& world, Position start,
                                       Position end, Position pos);
    static std::optional<int> coordinate(std::string_view token);
    static std::deque<Position> decode_nodes(std::string_view encoded, bool skip_first = true);
    Position redirect(const Navigation& world, Position pos, const RemoteMove& event);
    Position redirect(const Navigation& world, Position pos, RemoteStop event);
    static double cycle_ms(int speed);
    static bool should_walk(int stamina, int maximum);
    std::optional<MovePacket> start(const Journey& journey);
};
} // namespace ktmcore::gameplay
