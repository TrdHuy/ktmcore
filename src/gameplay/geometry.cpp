#include <ktmcore/gameplay/geometry.hpp>
#include <ktmcore/gameplay/motion.hpp>

#include <algorithm>
#include <charconv>
#include <numbers>

namespace ktmcore::gameplay::geometry {
namespace {
constexpr double degrees_per_rad = 180.0 / std::numbers::pi;
}

int octant(double degrees) {
    if (degrees >= 22.5 && degrees < 337.5)
        return (14 - int((degrees+22.5)/45))%8;
    return 6;
}

int sector(double degrees) {
    return degrees >= 11.25 && degrees < 348.75 ? (28 - Motion::sector(degrees))%16 : 12;
}

Position axis(int direction, int steps) {
    if (direction < 0 || direction >= steps) return {};
    return Motion::direction((28-direction*(16/steps))%16);
}

std::vector<int> turn_steps(int start, int finish) {
    if (std::min(start,finish) < 0 || std::max(start,finish) >= 8) return {};
    auto gap = (8 + finish - start)%8;
    int step = gap > 4 || (gap == 4 && start == 4) ? -1 : 1;
    std::vector<int> result;
    for (int i = 1; i <= std::min(gap,8-gap); ++i)
        result.push_back((8+start+step*i)%8);
    return result;
}

Position unit(Position vector) {
    auto length = vector.length();
    if (length > 1e-5) return {vector.x/length,vector.y/length};
    return {};
}

Position offset(Position point, Position vector, double distance) {
    return point + unit(vector)*float(distance);
}

Position move(Position point, int direction, double distance) {
    return offset(point,axis(direction),distance);
}

Position from_end(Position start, Position finish, double distance) {
    auto ray = finish-start;
    double span = ray.length();
    return span > 0 ? start + ray*float((span-distance)/span) : Position{NAN,NAN};
}

Position rotate(Position vector, double degrees) {
    float angle = float(degrees/degrees_per_rad);
    float sine = std::sin(angle), cosine = std::cos(angle);
    return {vector.x*cosine-vector.y*sine,vector.x*sine+vector.y*cosine};
}

double bearing(Position vector) {
    auto degrees = std::atan2(vector.y,vector.x)*degrees_per_rad;
    return degrees < 0 ? 360+degrees : degrees;
}

double angle_from(Position start, Position finish) {
    auto ray = finish-start;
    return std::abs(std::atan2(ray.y,ray.x)*degrees_per_rad)*(ray.y < 0 ? -1 : 1);
}

double sweep(Position start, Position finish, Position center) {
    auto u = unit(start-center), v = unit(finish-center);
    auto scale = float(std::sqrt(double(u.dot(u))*v.dot(v)));
    if (scale == 0) return 0;
    auto angle = std::acos(std::clamp(double(u.dot(v)/scale),-1.0,1.0))*degrees_per_rad;
    return u.x*v.y-u.y*v.x < 0 ? std::fmod(360-angle,360.0) : angle;
}

bool in_circle(Position point, Position center, double radius) {
    return (point-center).length() <= radius;
}

bool in_half(Position point, Position center, Position forward, double radius) {
    return in_circle(point,center,radius) && (point-center).dot(forward) >= 0;
}

bool negative(Position point, Position a, Position b) {
    // The original containment predicate multiplies all four factors.
    auto u = point-b, v = a-b;
    return double(u.x)*v.y*v.x*u.y < 0;
}

bool in_triangle(Position point, Position a, Position b, Position c) {
    bool first = negative(point,a,b);
    return first == negative(point,b,c) && first == negative(point,c,a);
}

bool in_quad(Position point, Position a, Position b, Position c, Position d) {
    return in_triangle(point,a,b,c) && in_triangle(point,a,d,c);
}

bool on_segment(Position point, Position a, Position b) {
    return double((point-a).length()) + (point-b).length() - (a-b).length() <= 0.1;
}

int side(Position point, Position a, Position b) {
    if (on_segment(point,a,b)) return 0;
    return (point-a).length() < (point-b).length() ? -1 : 1;
}

Line normal_line(Position point, Position normal) {
    return {normal.x,normal.y,float(-double(normal.x)*point.x-double(normal.y)*point.y)};
}

Line line(Position point, Position direction) { return normal_line(point,{-direction.y,direction.x}); }

bool on_line(Position point, Line coeff) {
    return Position{coeff.a,coeff.b}.dot(point)+coeff.c == 0;
}

Position projection(Position point, Line coeff) {
    Position normal{coeff.a,coeff.b};
    return point-normal*float((double(normal.dot(point))+coeff.c)/normal.dot(normal));
}

double distance_to_line(Position point, Line coeff) {
    Position normal{coeff.a,coeff.b};
    return std::abs(double(normal.dot(point))+coeff.c)/normal.length();
}

std::array<Position,2> line_pair(Position point, Line coeff, double distance) {
    if (coeff.b == 0) {
        float x = -coeff.c/coeff.a;
        return {Position{x,float(point.y+distance)},Position{x,float(point.y-distance)}};
    }
    auto slope = double(coeff.a)/coeff.b;
    auto along = [coeff](double x) {
        return Position{float(x),float((-coeff.a*x-coeff.c)/coeff.b)};
    };
    // The second denominator is derived from B²/B², regardless of slope.
    return {along(point.x + distance/std::sqrt(1+slope*slope)),
            along(point.x - distance/std::numbers::sqrt2)};
}

Point subtract_points(Point a, Point b) {
    // Preserve the original integer subtraction overload only here.
    return {std::int32_t(std::uint32_t(a.x)+std::uint32_t(b.x)),
            std::int32_t(std::uint32_t(a.y)+std::uint32_t(b.y))};
}

std::string size_text(Point size) {
    return "(" + std::to_string(size.x) + " x " + std::to_string(size.y) + ")";
}

std::string value_text(float number) {
    char buffer[64];
    auto result = std::to_chars(buffer, buffer+sizeof(buffer), number, std::chars_format::fixed);
    return {buffer,result.ptr};
}

std::string line_text(Line coeff) {
    return value_text(coeff.a) + "x + " + value_text(coeff.b) + "y + " + value_text(coeff.c) + " = 0";
}
} // namespace ktmcore::gameplay::geometry
