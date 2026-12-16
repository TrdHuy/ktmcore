#include <ktmcore/gameplay/conversions.hpp>
#include <ktmcore/gameplay/tasks.hpp>
#include <algorithm>
#include <charconv>

namespace ktmcore::gameplay {
int Conversions::to_octant(int sector) {
    if (sector < 0 || sector >= 13) return 7;
    return 2*(sector/4)+(sector%4 != 0);
}
int Conversions::to_sector(int octant) {
    return octant >= 0 && octant < 7 ? octant*2 : 14;
}
Position Conversions::grid(Position point, Position cell) { return {point.x/cell.x,point.y/cell.y}; }
Position Conversions::from_grid(Position index, Position cell) { return {index.x*cell.x,index.y*cell.y}; }
Position Conversions::map_position(Position point, Position world, Position image) {
    return grid(from_grid(point,image),world);
}
Position Conversions::world_position(Position pixel, Position world, Position image) {
    return map_position(pixel,image,world);
}
std::int64_t Conversions::unix_seconds(std::int64_t ticks, int offset) {
    // Combine whole seconds first to avoid overflowing on the epoch subtraction.
    auto seconds = ticks/10000000-62135596800LL-std::int64_t(offset)*60;
    auto fraction = ticks%10000000;
    if (seconds < 0 && fraction > 0) ++seconds;
    if (seconds > 0 && fraction < 0) --seconds;
    return seconds;
}
std::string Conversions::days(std::int64_t seconds) { return std::to_string(seconds/86400)+" ngày"; }
std::string Conversions::duration(std::int64_t seconds, bool long_names, bool with_days) {
    std::string result;
    if (with_days && seconds >= 86400) {
        result = days(seconds);
        seconds %= 86400;
    }
    auto append = [&](int unit, const char* suffix) {
        auto count = seconds/unit;
        seconds %= unit;
        if (count <= 0) return;
        if (!result.empty()) result += long_names ? " " : ":";
        result += std::to_string(count);
        if (long_names) result += suffix;
    };
    append(3600," giờ");
    append(60," phút");
    append(1," giây");
    if (result.empty()) return long_names ? "0 giây" : "00:00";
    return result;
}
std::string Conversions::signed_label(double value) {
    double n = std::abs(value);
    int precision = n > 1 && std::isfinite(n) ? std::max(0,14-int(std::log10(n))) : 14;
    char buffer[340];
    auto last = std::to_chars(buffer,buffer+sizeof(buffer),n,std::chars_format::fixed,precision).ptr;
    if (precision) {
        while (last > buffer && last[-1] == '0') --last;
        if (last > buffer && last[-1] == '.') --last;
    }
    return (value >= 0 ? "+" : "-")+std::string(buffer,last);
}
std::string Conversions::decimal_label(std::optional<double> value) {
    if (!value || !std::isfinite(*value) || *value >= 0x1p63 || *value < -0x1p63) return ",";
    auto magnitude = std::abs(*value);
    int rest = 0;
    if (magnitude >= 0.0001) {
        auto scale = std::pow(10.,6-std::floor(std::log(magnitude)/std::log(10.)));
        auto amount = std::round(magnitude*scale)*100/scale;
        rest = int(std::fmod(std::trunc(amount),100.));
    }
    return Tasks::number(std::int64_t(*value))+","+std::to_string(*value < 0 ? -rest : rest);
}
} // namespace ktmcore::gameplay
