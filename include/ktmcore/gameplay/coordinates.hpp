#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace ktmcore::gameplay {

struct Point {
    std::int32_t x{}, y{};
    constexpr bool operator==(const Point&) const = default;
    constexpr std::int32_t hash() const { return x ^ y; }
    static constexpr Point unpack(std::int32_t word) { return {word & 0xffff, word >> 16}; }
};

struct Position {
    float x{}, y{};
    bool operator==(const Position&) const = default;
    Position operator+(Position b) const { return {x + b.x, y + b.y}; }
    Position operator-(Position b) const { return {x - b.x, y - b.y}; }
    Position operator*(float factor) const { return {x * factor, y * factor}; }
    float dot(Position b) const { return x * b.x + y * b.y; }
    float length() const { return std::sqrt(dot(*this)); }
    static Position from(Point p) { return {static_cast<float>(p.x), static_cast<float>(p.y)}; }
    bool fits() const;
    std::optional<Point> truncate() const;
    std::optional<Point> ceiling() const;
    std::optional<Point> nearest() const;
};

std::optional<Point> approach(Position hero, Position target);

struct CameraFollow {
    Position point{}, velocity{};
    bool tracking{};
    void reset();
    Position advance(Position target, double seconds, bool smooth = true);
};

enum class LandmarkKind { npc, monster, gather };
struct Landmark {
    std::int32_t id{};
    std::string label;
    Position position{};
};

class MapPoints {
public:
    void add(LandmarkKind kind, Landmark row);
    const std::vector<Landmark>& rows(LandmarkKind kind) const;
    std::optional<Position> lookup(LandmarkKind kind, std::int32_t id) const;

private:
    struct Layer {
        std::vector<Landmark> rows;
        std::unordered_map<std::int32_t, Position> positions;
    };
    std::array<Layer, 3> layers_;
};
} // namespace ktmcore::gameplay
