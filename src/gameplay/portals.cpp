#include <ktmcore/gameplay/portals.hpp>
#include <algorithm>
#include <limits>

namespace ktmcore::gameplay {

std::optional<Gate> Gates::describe(const Portal& row, const MapCatalog& maps) {
    auto it = maps.find(row.destination);
    if (it == maps.end()) return std::nullopt;
    const auto& type = it->second.type;
    int index = type == "village" ? 1 : type == "faction" ? 2 : type == "fight" ? 3 : 0;
    return Gate{row,index,it->second.level};
}

std::optional<GateEvent> Gates::poll(double dt, Position hero, int level,
                                     std::span<const Portal> portals, const MapCatalog& maps) {
    timer_ += dt;
    if (timer_ < 2) return std::nullopt;
    timer_ = 0;
    auto point = hero.truncate();
    if (!point) return std::nullopt;
    for (const auto& p : portals) {
        auto gate = describe(p,maps);
        if (!gate) continue;
        auto distance = (Position::from(*point)-p.position).length();
        // The server rejects an exact-radius request.
        if (distance >= p.radius) {
            warned_.erase(p.key);
            continue;
        }
        if (level < gate->level) {
            if (warned_.insert(p.key).second)
                return GateEvent{"Bản đồ này yêu cầu nhân vật đạt cấp " +
                                 std::to_string(gate->level) + " trở lên."};
            continue;
        }
        return GateEvent{"",p.key,p.destination,p.exit,distance,p.radius};
    }
    return std::nullopt;
}

void Portals::reset(bool playing, std::span<const Portal> points, const MapCatalog* maps,
                    std::int64_t now) {
    for (auto& unit : units_) idle_.push_back(unit.slot);
    active_.clear();
    units_.clear();
    started_ = now;
    next_sample_ = std::min(now, std::numeric_limits<std::int64_t>::max()-200) + 200;
    if (!playing) return;
    for (auto& point : points) {
        if (point.id == -1 || (maps && !maps->contains(point.destination))) continue;
        if (active_.size() >= 10) break;
        active_.push_back(point);
        auto slot = idle_.empty() ? allocated_++ : idle_.front();
        if (!idle_.empty()) idle_.pop_front();
        units_.push_back({slot});
    }
}

void Portals::tick(std::int64_t now, std::span<const std::uint8_t> zones, int side) {
    if (units_.empty()) return;
    auto phase = double((now%1000 - started_%1000 + 2000)%1000)/1000.0;
    bool sample = now >= next_sample_;
    if (sample) next_sample_ = std::min(now, std::numeric_limits<std::int64_t>::max()-200) + 200;
    for (std::size_t i = 0; i < units_.size(); ++i) {
        auto& unit = units_[i];
        unit.phase = phase;
        if (!sample) continue;
        auto p = active_[i].position;
        unit.depth = p.y;
        if (side <= 0 || zones.size() != std::uint64_t(side)*std::uint64_t(side)) continue;
        auto cell = Position{p.x/20, p.y/20}.truncate();
        if (cell && cell->x >= 0 && cell->y >= 0 && cell->x < side && cell->y < side)
            unit.alpha = (zones[std::size_t(cell->x)*side + cell->y] & 1) ? .5f : 1.f;
    }
}

void ObstacleMarks::enable(bool value) {
    enabled_ = value;
    retry_ = 0;
}

void ObstacleMarks::update(double dt, Position leader, Point server, Point extent, Point cell,
                           std::span<const std::uint8_t> grid) {
    if (!enabled_) return;
    retry_ -= dt;
    if (retry_ > 0) return;
    if (cell.x <= 0 || cell.y <= 0 || extent.x <= 0 || extent.y <= 0 ||
        grid.size() != std::uint64_t(extent.x)*std::uint64_t(extent.y)) {
        retry_ = 1;
        return;
    }
    auto point = local ? Position{leader.x/float(cell.x),leader.y/float(cell.x)}
                       : Position::from({server.x/cell.x,server.y/cell.y});
    auto center = point.truncate();
    if (!center) return;
    using Wide = std::int64_t;
    auto left = std::max<Wide>(0, Wide(center->x)-15);
    auto top = std::max<Wide>(0, Wide(center->y)-15);
    auto right = std::min<Wide>(extent.x-1, Wide(std::floor(double(point.x)+15))+1);
    auto bottom = std::min<Wide>(extent.y-1, Wide(std::floor(double(point.y)+15))+1);
    for (auto y = top; y < bottom; ++y) {
        for (auto x = left; x < right; ++x) {
            Point key{int(x-center->x),int(y-center->y)};
            auto it = std::find_if(slots_.begin(),slots_.end(),[&](const Slot& s){ return s.index == key; });
            if (grid[y*extent.x+x] == 1) {
                if (it != slots_.end()) slots_.erase(it);
            } else {
                Position p{float(x*cell.x),float(y*cell.y)};
                Slot value{key,p-leader,Position::from(cell)};
                if (it == slots_.end()) slots_.push_back(value);
                else *it = value;
            }
        }
    }
}

std::vector<Mark> ObstacleMarks::rectangles(Position leader, Position origin) const {
    std::vector<Mark> result;
    for (const auto& slot : slots_) {
        Position p = leader + slot.offset;
        p.y = -p.y;
        result.push_back({origin + p - slot.size*.5f,slot.size});
    }
    return result;
}
} // namespace ktmcore::gameplay
