#pragma once
#include <ktmcore/gameplay/coordinates.hpp>
#include <concepts>

namespace ktmcore::gameplay {
struct Conversions {
    static int to_octant(int sector);
    static int to_sector(int octant);
    static Position grid(Position point, Position cell = {20,20});
    static Position from_grid(Position index, Position cell = {20,20});
    static Position map_position(Position point, Position world, Position image);
    static Position world_position(Position pixel, Position world, Position image);
    static std::int64_t unix_seconds(std::int64_t local_ticks, int epoch_offset_minutes);
    static std::string days(std::int64_t seconds);
    static std::string duration(std::int64_t seconds, bool long_names = true, bool with_days = true);
    template<std::integral T> static std::string signed_label(T value) {
        return (value >= 0 ? "+" : "")+std::to_string(value);
    }
    static std::string signed_label(double value);
    static std::string decimal_label(std::optional<double> value);
};
} // namespace ktmcore::gameplay
