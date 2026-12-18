#include <ktmcore/gameplay/travel.hpp>
#include <algorithm>
#include <utility>

namespace ktmcore::gameplay {
Travel::Travel(TravelData data) : data_(std::move(data)) {}

void Travel::Network::add(const std::vector<Link>& links) {
    for (const auto& link : links) {
        if (graph.add(link.from, link.to, link.weight))
            outgoing[link.from].push_back(link);
    }
}

bool Travel::has_item(std::int32_t item) const { return data_.items.contains(item); }

Travel::Network& Travel::network() {
    static const TravelData::Sets empty;
    const auto& sets = has_item(selected_) ? data_.items.at(selected_) : empty;
    auto [it, inserted] = cache_.try_emplace(sets);
    if (inserted) {
        for (auto index : sets)
            if (index < data_.sets.size()) it->second.add(data_.sets[index]);
        it->second.add(data_.common);
    }
    return it->second;
}

void Travel::prepare(std::int32_t item) {
    selected_ = has_item(item) ? item : -1;
    network();
}

const std::vector<MapId>& Travel::find(std::int32_t item, MapId start, std::span<const MapId> goals) {
    prepare(item);
    current_ = network().graph.path(start, goals);
    return current_;
}

Travel::Action Travel::action(const Link& link, Position hero) {
    if (link.weight == 1 && link.position == Point{-1,-1}) return Action::item;
    bool npc = link.weight == 10;
    if ((hero - Position::from(link.position)).length() > (npc ? 40 : 10)) return Action::walk;
    if (npc) return Action::npc;
    return link.weight == 100 ? Action::wait : Action::item;
}

Travel::Action Travel::wait_action(double now, double deadline, bool retried) {
    if (now < deadline) return Action::wait;
    return retried ? Action::stop : Action::retry;
}

std::optional<Link> Travel::edge(MapId from, MapId to, Position hero) {
    auto& outgoing = network().outgoing;
    auto it = outgoing.find(from);
    if (it == outgoing.end()) return std::nullopt;
    std::optional<Link> best;
    float distance{};
    for (const auto& link : it->second) {
        if (link.to != to) continue;
        auto d = (hero - Position::from(link.position)).length();
        if (!best || link.weight < best->weight || (link.weight == best->weight && d < distance)) {
            best = link;
            distance = d;
        }
    }
    return best;
}

void Itinerary::trace(std::string_view event, double now) {
    if (diagnostics) {
        ++sequence;
        diagnostics(*this, event, now);
    }
}

void Itinerary::clear_portal(double now) {
    if (portal) trace("wait_cleared", now);
    portal.reset();
    retried = false;
    deadline = 0;
}

void Itinerary::stop(double now) {
    if (!path.empty()) trace("route_stop", now);
    clear_portal(now);
    path.clear();
    npc = entry_role = 0;
    target.reset();
    waiting_map = -1;
    loading = false;
    poll = 0;
}

TripResult Itinerary::fail(std::string message, double now) {
    stop(now);
    return {.kind=TripResult::Kind::warning, .warning=std::move(message)};
}

TripResult Itinerary::start(Travel& graph, std::span<const std::int32_t> goods, MapId here,
                            std::span<const MapId> goals, std::int32_t wanted, double now) {
    stop(now);
    std::int32_t item = -1;
    for (auto id : goods) {
        if (graph.has_item(id)) {
            item = id;
            break;
        }
    }
    path = graph.find(item,here,goals);
    if (path.empty()) return fail("Không tìm thấy đường đi tương ứng!", now);
    ++route_id;
    region = here;
    npc = wanted;
    return {};
}

std::vector<Position> Itinerary::entry_path(Travel& graph, const Navigation& terrain,
                                            MapId here, Position hero) const {
    auto at = std::find(path.begin(), path.end(), here);
    if (at == path.end() || at + 1 == path.end()) return {};
    auto link = graph.edge(here, at[1], hero);
    if (!link || Travel::action(*link, hero) != Travel::Action::walk ||
        !terrain.walkable || !terrain.walkable(hero) || !terrain.journey) return {};
    auto route = terrain.journey(hero, Position::from(link->position), hero);
    return route.path ? std::move(*route.path) : std::vector<Position>{};
}

void Itinerary::entering(double now, std::int32_t role) {
    if (path.empty()) return;
    trace("entry_begin", now);
    clear_portal(now);
    loading = true;
    entry_role = role;
    entry_deadline = now + 12;
}

void Itinerary::entered(double now, std::int32_t role) {
    if (!loading || entry_role != role) return;
    loading = false;
    poll = now + 1;
    trace("entry_confirm", now);
}

std::uint32_t Itinerary::request_id(MapId here, MapId goal) const {
    return portal && portal->from == here && portal->to == goal ? attempt : 0;
}

void Itinerary::rejected(MapId here, MapId goal, std::uint32_t id, double now) {
    if (id && id == request_id(here, goal) && !retried) {
        deadline = std::min(deadline, now + 2);
        trace("rejection_applied", now);
    }
}

TripResult Itinerary::tick(Travel& graph, bool selected_item_available, MapId here,
                           Position hero, bool busy, double now) {
    using Kind = TripResult::Kind;
    advancing = false;
    if (path.empty()) return {};
    region = here;
    leader = hero;
    if (loading) {
        if (now < entry_deadline) return {};
        trace("entry_timeout", now);
        return fail("Máy chủ chưa xác nhận vào bản đồ. Hãy thử lại!", now);
    }
    if (now < poll) return {};
    if (waiting_map == here) {
        if (now < transfer_deadline) return {};
        trace("transfer_timeout", now);
        return fail("Không thể chuyển bản đồ khi tự tìm đường. Hãy thử lại!", now);
    }
    waiting_map = -1;
    if (busy) return {};
    poll = now + 1;
    advancing = true;
    auto at = std::find(path.begin(), path.end(), here);
    if (at == path.end()) return fail("Tuyến tự tìm đường không còn phù hợp. Hãy thử lại!", now);
    if (at + 1 == path.end()) {
        auto result = target ? TripResult{.kind=Kind::destination, .point=*target}
                             : TripResult{.kind=Kind::npc, .npc=npc};
        stop(now);
        return result;
    }
    if (graph.selected() != -1 && !selected_item_available) {
        const auto& route = graph.find(-1, here, std::span(path).last(1));
        if (route.empty()) return fail("Không tìm thấy đường đi, hãy thử lại!", now);
        clear_portal(now);
        ++route_id;
        path = route;
        return {.kind=Kind::warning,
                .warning="Không có truyền tống phù hoặc đã hết hạn sử dụng, chuyển qua tìm đường thường!"};
    }
    auto link = graph.edge(here, at[1], hero);
    if (!link) return fail("Không tìm thấy đường đi, hãy thử lại!", now);
    auto point = Position::from(link->position);
    if (portal == link && Travel::wait_action(now,deadline,retried) != Travel::Action::wait) {
        if (retried) {
            trace("wait_timeout", now);
            return fail("Chưa qua được cổng dịch chuyển. Hãy thử lại!", now);
        }
        retried = true;
        deadline = now + 6;
        trace("wait_retry", now);
        return {.kind=(hero-point).length() <= 10 ? Kind::step : Kind::walk, .point=point};
    }
    switch (Travel::action(*link, hero)) {
    case Travel::Action::walk:
        trace("follow_edge", now);
        return {.kind=Kind::walk, .point=point};
    case Travel::Action::wait:
        if (portal != link) {
            portal = link;
            if (!++attempt) attempt = 1;
            retried = false;
            deadline = now + 6;
            trace("wait_begin", now);
        }
        return {};
    default:
        waiting_map = here;
        transfer_deadline = now + 12;
        return {.kind=Kind::transfer, .item=link->weight == 10 ? -1 : graph.selected(),
                .goal=link->to, .use_npc=link->weight == 10};
    }
}
} // namespace ktmcore::gameplay
