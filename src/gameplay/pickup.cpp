#include <ktmcore/gameplay/pickup.hpp>
#include <ktmcore/gameplay/spells.hpp>
#include <limits>

namespace ktmcore::gameplay {
void Pickup::refresh(std::int64_t now) {
    if (now >= reset_at) {
        attempted.clear();
        reset_at = now + interval_ms::clear_drops;
    }
}

bool Pickup::accepts(const Drop& row, const BagCatalog& items, const PickupRules& options) {
    if (automation::crystal_level(row.item) > 0)
        return options.crystals && automation::crystal_allowed(row.item,options.minimum_level);
    if (auto item = items.find(row.item); item != items.end() && item->second.equipment)
        return options.equipment && row.stars > options.minimum_stars;
    return options.other;
}

bool Pickup::full(Goods goods) {
    int count = 0;
    for (auto& row : goods) if (row.slot < 0 && ++count >= 100) return true;
    return false;
}

std::int64_t Pickup::choose(std::int64_t now, Position hero, std::span<const Drop> drops,
                             const BagCatalog& items, Goods goods, const PickupRules& options,
                             bool fighting, bool idle) {
    if (fighting) refresh(now);
    if (!fighting || !idle || now < check_at || !options.enabled) return -1;
    check_at = now + scan_ms;
    if (drops.empty() || full(goods) || options.radius < 0) return -1;
    std::int64_t selected = -1;
    double best = std::numeric_limits<double>::infinity();
    double radius = double(options.radius)*options.radius;
    for (auto& drop : drops) {
        auto ray = hero-drop.point;
        double distance = ray.dot(ray);
        if (distance <= radius && distance < best && accepts(drop,items,options)) {
            selected = drop.id;
            best = distance;
        }
    }
    // A pack still on the ground remains eligible at the next scan.
    if (selected >= 0) attempted.insert(selected);
    return selected;
}

namespace equipment {
bool fits(std::span<const int> series, int source, int target) {
    return source >= 0 && std::size_t(source) < series.size() && series[source] == target;
}

int slot(int detail) {
    constexpr std::array slots{-1,3,3,1,7,8,6,4,2,0,5,9,10,11,12,13,14,15,16};
    return detail >= 0 && std::size_t(detail) < slots.size() ? slots[detail] : -1;
}

std::optional<std::array<int,2>> activation(int index) {
    constexpr std::array<std::array<int,2>,13> pairs{{
        {1,8},{7,2},{9,5},{8,1},{3,0},{4,6},{0,3},{5,9},{2,7},{6,4},{10,10},{11,11},{12,12}
    }};
    if (index < 0 || std::size_t(index) >= pairs.size()) return {};
    return pairs[index];
}

std::string label(ItemId id, std::string_view name, std::int64_t value) {
    return "ID = "+std::to_string(id)+", Name = "+std::string(name)+", Value = "+std::to_string(value);
}
int tier(int units) { return units < 13 ? 0 : units >= 19 ? 4 : (units-11)/2; }
} // namespace equipment
} // namespace ktmcore::gameplay
