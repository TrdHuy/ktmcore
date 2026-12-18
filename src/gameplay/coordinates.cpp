#include <ktmcore/gameplay/coordinates.hpp>
#include <utility>

namespace ktmcore::gameplay {
namespace {
std::int32_t even(float value) {
    auto low = std::floor(value);
    auto integer = static_cast<std::int32_t>(low);
    auto fraction = double(value) - low;
    if (fraction > 0.5 || (fraction == 0.5 && integer % 2 != 0)) ++integer;
    return integer;
}
}

bool Position::fits() const {
    return x >= -0x1p31f && x < 0x1p31f && y >= -0x1p31f && y < 0x1p31f;
}

std::optional<Point> Position::truncate() const {
    if (!fits()) return std::nullopt;
    return Point{static_cast<std::int32_t>(x), static_cast<std::int32_t>(y)};
}

std::optional<Point> Position::ceiling() const {
    return Position{std::ceil(x), std::ceil(y)}.truncate();
}

std::optional<Point> Position::nearest() const {
    if (!fits()) return std::nullopt;
    return Point{even(x), even(y)};
}

std::optional<Point> approach(Position hero, Position target) {
    auto delta = target - hero;
    auto distance = delta.length();
    Position direction{};
    if (distance != 0) direction = {delta.x / distance, delta.y / distance};
    return (hero + direction * (distance - 45.0f)).truncate();
}

void CameraFollow::reset() {
    tracking = false;
    velocity = {};
}

Position CameraFollow::advance(Position target, double seconds, bool smooth) {
    if (!tracking || !smooth) {
        tracking = smooth;
        point = target;
        velocity = {};
        return point;
    }
    if (seconds <= 0) return point;
    constexpr float rate = 2.0f / 0.05f;
    const double factor = rate * seconds;
    const auto decay = static_cast<float>(1.0 / (1.0 + factor + 0.48*factor*factor +
                                                 0.235*factor*factor*factor));
    auto error = point - target;
    auto delta = (velocity + error * rate) * static_cast<float>(seconds);
    velocity = (velocity - delta * rate) * decay;
    auto next = target + (error + delta) * decay;
    if ((target - point).dot(next - target) > 0) {
        velocity = {};
        next = target;
    }
    return point = next;
}

void MapPoints::add(LandmarkKind kind, Landmark row) {
    auto& layer = layers_.at(static_cast<std::size_t>(kind));
    layer.positions[row.id] = row.position;
    layer.rows.emplace_back(std::move(row));
}

const std::vector<Landmark>& MapPoints::rows(LandmarkKind kind) const {
    return layers_.at(static_cast<std::size_t>(kind)).rows;
}

std::optional<Position> MapPoints::lookup(LandmarkKind kind, std::int32_t id) const {
    const auto& positions = layers_.at(static_cast<std::size_t>(kind)).positions;
    auto it = positions.find(id);
    if (it == positions.end()) return std::nullopt;
    return it->second;
}
} // namespace ktmcore::gameplay
