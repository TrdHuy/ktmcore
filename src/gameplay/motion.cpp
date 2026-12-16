#include <ktmcore/gameplay/motion.hpp>
#include <algorithm>
#include <charconv>
#include <numbers>

namespace ktmcore::gameplay {
namespace {
constexpr Position directions[] = {
    {1,0},{1,.41f},{1,1},{.41f,1},{0,1},{-.41f,1},{-1,1},{-1,.41f},
    {-1,0},{-1,-.41f},{-1,-1},{-.41f,-1},{0,-1},{.41f,-1},{1,-1},{1,-.41f}
};

Position normalized(Position delta) {
    auto length = delta.length();
    if (length == 0) return {};
    return {delta.x / length, delta.y / length};
}

Position integer(Position p) {
    if (auto point = p.truncate()) return Position::from(*point);
    return p;
}

double angle(Position v) {
    return std::atan2(v.y,v.x) * (180.0 / std::numbers::pi);
}

int facing_for(double degrees) {
    return (14 - static_cast<int>(std::floor((degrees + 22.5) / 45))) % 8;
}
}

Position Motion::follow_point(Position pos, Position target, int speed, bool walk) {
    auto velocity = float(speed) * 15 / (walk ? 2 : 1);
    return integer(pos + normalized(target-pos) * velocity * (follow_ms/1000.0f));
}

void Motion::defer_departure(Position pos, int speed) {
    if (!initial) return;
    for (auto node : path) {
        if (node == pos) continue;
        if ((node-pos).length() > velocity(speed)*0.025) facing = heading(node-pos);
        departure = std::move(packet);
        packet = {};
        return;
    }
}

void Motion::release_departure() {
    packet = std::move(departure);
    departure = {};
    initial = false;
}

Position Motion::direction(int sector) {
    return sector >= 0 && sector < 16 ? directions[sector] : Position{};
}

int Motion::heading(Position step) { return facing_for(angle(step)); }

std::vector<int> Motion::entry_headings(std::span<const Position> points, Position origin) {
    std::vector<int> result;
    for (std::size_t i = 1; i < points.size(); ++i) {
        auto point = integer(points[i]);
        if (point != origin) {
            auto direction = heading(point - origin);
            if (std::find(result.begin(),result.end(),direction) == result.end()) {
                result.push_back(direction);
                if (result.size() == 2) break;
            }
        }
        origin = point;
    }
    return result;
}

int Motion::sector(double degrees) {
    if (degrees >= 123.72 && degrees < 123.75) return 0;
    if (!std::isfinite(degrees)) return -1;
    return static_cast<int>(std::floor((std::fmod(degrees,360.0) + 11.25)/22.5)) % 16;
}

int Motion::sample(Position intent, std::int64_t now, bool locked) {
    if (std::abs(intent.x) < 1e-5f && std::abs(intent.y) < 1e-5f) {
        bool release = held;
        held = false;
        return release ? -2 : -1;
    }
    if (!std::isfinite(intent.x) || !std::isfinite(intent.y)) return -1;
    held = true;
    double degrees = angle(intent);
    if (degrees < 0) degrees += 360;
    auto elapsed = now < last ? 0 : std::uint64_t(now) - std::uint64_t(last);
    if (locked) {
        if (elapsed >= 200) {
            facing = facing_for(degrees);
            previous = -1;
            last = now;
        }
        return -1;
    }
    auto direction = sector(degrees);
    if (elapsed < (direction == previous ? 1000u : 200u)) return -1;
    previous = direction;
    last = now;
    return direction;
}

Position Motion::advance(const Navigation& world, Position pos, Position intent, int speed,
                         std::int64_t now, double dt, bool locked, bool allow_input) {
    return integrate(drive(world,pos,intent,speed,now,locked,allow_input),speed,dt);
}

Position Motion::drive(const Navigation& world, Position pos, Position intent, int speed,
                       std::int64_t now, bool locked, bool allow_input) {
    packet = {};
    auto command = allow_input ? sample(intent,now,locked) : -1;
    if (command == -2) {
        bool sent = !departure.index() && !path.empty();
        cancel();
        if (auto stop = pos.truncate(); sent && stop) packet = StopPacket{*stop, facing};
    } else if (command >= 0 && speed > 0 && world.joystick_route) {
        auto target = pos + normalized(directions[command])*float(speed)*15*1.5f;
        auto journey = world.joystick_route(pos,target);
        if (journey.path && !journey.path->empty()) {
            start(journey);
            pos = integer(journey.origin);
        }
    }
    return pos;
}

void Motion::stamina(int current, int maximum) {
    tired = should_walk(current,maximum);
    exhausted = maximum > 0 && std::int64_t(current)*100 < std::int64_t(maximum)*5;
}

double Motion::velocity(int speed) const { return std::floor(speed*15.0 / (walking ? 2 : 1)); }
bool Motion::interpolating() const { return !path.empty() && waypoint == path.front(); }

Position Motion::integrate(Position pos, int speed, double dt) {
    if (departure.index()) return pos;
    while (!path.empty() && dt > 0 && speed > 0) {
        if (!interpolating() && exhausted) walking = true;
        auto rate = velocity(speed);
        if (!interpolating() || rate != segment_rate) {
            origin_point = pos;
            waypoint = path.front();
            segment_time = 0;
            segment_span = (*waypoint-pos).length() / rate;
            segment_rate = rate;
            if (segment_span > 0.025) facing = heading(normalized(*waypoint-pos));
        }
        if (segment_span >= 0.01) {
            segment_time += dt;
            if (segment_time + 1e-7 < segment_span)
                return integer(origin_point + (*waypoint-origin_point)*float(segment_time/segment_span));
            dt = 0;
        }
        pos = integer(path.front());
        path.pop_front();
        waypoint.reset();
    }
    if (path.empty() && final_heading >= 0) {
        facing = final_heading;
        final_heading = -1;
    }
    return pos;
}

void Motion::cancel() {
    waypoint.reset();
    following = -1;
    initial = false;
    departure = {};
    packet = {};
    marker.reset();
    navigating = false;
    path.clear();
    final_heading = -1;
    walking = false;
}

std::deque<Position> Motion::between(const Navigation& world, Position start, Position end, Position pos) {
    if (start == Position{} || end == Position{} || !world.journey) return {};
    auto journey = world.journey(start,end,pos);
    if (!journey.path || journey.path->size() < 2) return {};
    return {journey.path->begin(), journey.path->end()};
}

std::optional<int> Motion::coordinate(std::string_view token) {
    while (!token.empty() && static_cast<unsigned char>(token.front()) <= 32) token.remove_prefix(1);
    while (!token.empty() && static_cast<unsigned char>(token.back()) <= 32) token.remove_suffix(1);
    if (token.empty()) return std::nullopt;
    if (token.front() == '+') {
        token.remove_prefix(1);
        if (token.empty() || token.front() == '-') return std::nullopt;
    }
    int number{};
    auto end = token.data() + token.size();
    auto result = std::from_chars(token.data(),end,number);
    if (result.ptr != end || result.ec != std::errc{}) return std::nullopt;
    return number;
}

std::deque<Position> Motion::decode_nodes(std::string_view encoded, bool skip_first) {
    auto split = encoded.find('|');
    if (split == encoded.npos) return {};
    if (skip_first) encoded.remove_prefix(split+1);
    std::deque<Position> points;
    while (true) {
        split = encoded.find('|');
        auto pair = encoded.substr(0,split);
        auto separator = pair.find('_');
        if (separator == pair.npos) return {};
        auto x = coordinate(pair.substr(0,separator));
        pair.remove_prefix(separator + 1);
        auto y = coordinate(pair.substr(0,pair.find('_')));
        if (!x || !y) return {};
        points.push_back(Position::from({*x,*y}));
        if (split == encoded.npos) return points;
        encoded.remove_prefix(split + 1);
    }
}

Position Motion::redirect(const Navigation& world, Position pos, RemoteStop event) {
    cancel();
    if ((pos-event.stop).length() <= 20) {
        facing = event.direction;
        return event.stop;
    }
    path = between(world,pos,event.stop,pos);
    if (!path.empty()) final_heading = event.direction;
    return pos;
}

Position Motion::redirect(const Navigation& world, Position pos, const RemoteMove& event) {
    cancel();
    if ((pos-event.from).length() >= 500) pos = event.from;
    path = event.nodes.empty() ? between(world,event.from,event.to,pos) : decode_nodes(event.nodes);
    if (!path.empty()) walking = event.walk || exhausted;
    return pos;
}

double Motion::cycle_ms(int speed) { return 100 + 700*(1 - std::clamp(speed,0,30)/30.0); }
bool Motion::should_walk(int current, int maximum) {
    return maximum > 0 && std::trunc(current*100.0/maximum) <= 5;
}

std::optional<MovePacket> Motion::start(const Journey& journey) {
    auto origin = journey.origin.truncate(), target = journey.target.truncate();
    if (!journey.path || journey.path->size() < 2 || !origin || !target) return std::nullopt;
    MovePacket request{*origin,*target,{}};
    std::deque<Position> pending;
    for (auto point : *journey.path) {
        auto node = point.truncate();
        if (!node) return std::nullopt;
        if (!request.path.empty()) request.path += '|';
        request.path += std::to_string(node->x) + "_" + std::to_string(node->y);
        pending.push_back(Position::from(*node));
    }
    bool starting = path.empty() || departure.index();
    cancel();
    initial = starting;
    walking = tired;
    pending.pop_front();
    path = std::move(pending);
    packet = request;
    return request;
}
} // namespace ktmcore::gameplay
