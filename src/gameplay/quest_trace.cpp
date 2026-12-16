#include <ktmcore/gameplay/quest_trace.hpp>
#include <algorithm>

namespace ktmcore::gameplay {
namespace {
std::string coordinates(Position value) {
    auto point = value.truncate().value_or(Point{});
    return " x="+std::to_string(point.x)+" y="+std::to_string(point.y);
}
}

void QuestTrace::configure(std::string_view search) {
    if (initialized_) return;
    initialized_ = true;
    if (search.starts_with('?')) search.remove_prefix(1);
    constexpr std::string_view prefix = "ktmMonsterTraceRole=";
    while (!search.empty()) {
        auto next = search.find('&');
        auto arg = search.substr(0,next);
        search.remove_prefix(next == search.npos ? search.size() : next+1);
        if (arg == "ktmMonsterTraceCase=115") {
            task_ = 268;
            zone_ = 74;
            resource_ = 367;
        }
        if (role_ || !arg.starts_with(prefix)) continue;
        auto value = arg.substr(prefix.size());
        while (!value.empty() && static_cast<unsigned char>(value.front()) <= 32) value.remove_prefix(1);
        while (!value.empty() && static_cast<unsigned char>(value.back()) <= 32) value.remove_suffix(1);
        if (value.size() <= 11) role_ = std::max(0,Motion::coordinate(value).value_or(0));
    }
}

std::string QuestTrace::follow(int id, int map, Position hero, std::int64_t now) {
    if (!role_ || role_ != player || task_ != id) return {};
    expiry_ = now + (id == 268 ? 180000 : 120000);
    last_target_ = -1;
    return position_line("follow",id,map,hero,now);
}

int QuestTrace::watching(int map, std::int64_t now) const {
    return role_ && role_ == player && zone_ == map && now < expiry_ ? resource_ : 0;
}

std::string QuestTrace::log_line(const std::string& message) const {
    auto stamp = utc_stamp ? utc_stamp() : std::string{};
    auto line = std::string(task_ == 268 ? "[KTM115] " : "[KTM107] ") + stamp +
                "Z client role=" + std::to_string(role_) + " map=" + std::to_string(zone_)+" "+message;
    if (sink) sink(line);
    return line;
}

std::string QuestTrace::position_line(std::string_view stage, int id, int map, Position hero,
                                       std::int64_t now) {
    if (task_ != id || !watching(map,now)) return {};
    return log_line(std::string(stage)+coordinates(hero));
}

std::string QuestTrace::destination(int code, int map, Position point, std::int64_t now) {
    if (code != resource_ || !watching(map,now)) return {};
    return log_line("destination"+coordinates(point));
}

std::string QuestTrace::spawn(std::string_view stage, const Monster& row, int map, std::int64_t now) {
    if (row.code != resource_ || !watching(map,now)) return {};
    return log_line(std::string(stage)+" object="+std::to_string(row.id)+" hp="+
                    std::to_string(row.hp)+coordinates(row.point));
}

std::string QuestTrace::target(int id, int map, ActorId selected, const Population& data,
                               std::int64_t now) {
    auto actor = std::max<ActorId>(0,selected);
    if (task_ != id || actor == last_target_ || !watching(map,now)) return {};
    last_target_ = actor;
    if (!actor) return log_line("target none");
    auto unit = data.monster(actor);
    return log_line("target object="+std::to_string(actor)+" resource="+
                    (unit ? std::to_string(unit->code) : "unknown"));
}
} // namespace ktmcore::gameplay
