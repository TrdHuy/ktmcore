#include <ktmcore/gameplay/interactions.hpp>
#include <limits>

namespace ktmcore::gameplay {
namespace {
std::optional<Position> approach_point(Position hero, Position point) {
    if (auto goal = approach(hero,point)) return Position::from(*goal);
    return {};
}
std::optional<Position> reachable(Position hero, Position point, const Navigation& terrain) {
    if (!terrain.walkable) return {};
    auto goal = approach_point(hero,point);
    if (goal && terrain.walkable(*goal)) return goal;
    if (terrain.walkable(point)) return point;
    return {};
}
}

void QuestResident::reset() {
    deadline = selected = generation = -1;
    poll_at = 0;
}

const Resident* QuestResident::nearest(Residents units, int code, Position hero, ActorId only) {
    const Resident* found = nullptr;
    float best = std::numeric_limits<float>::infinity();
    for (auto& row : units) {
        if (row.code != code || (only != -1 && row.id != only)) continue;
        auto delta = hero-row.point;
        auto distance = delta.dot(delta);
        if (distance < best) {
            found = &row;
            best = distance;
        }
    }
    return found;
}

bool QuestResident::interrupted(std::optional<Position> path_end, std::int64_t current) const {
    if (generation != -1 && generation != current) return true;
    return path_end && (deadline >= 0 || (selected != -1 && *path_end != destination));
}

Interaction QuestResident::lookup(Residents units, int code, Position hero, std::int64_t current,
                                   bool pickup, std::int64_t now) {
    if (selected != -1 && (hero-destination).length() > 1) {
        reset();
        return {};
    }
    if (now < poll_at) return {.wait=true};
    auto row = nearest(units,code,hero,selected);
    if (!row) {
        if (selected != -1) {
            reset();
            return {};
        }
        if (pickup) {
            if (deadline < 0) {
                deadline = now + 3000;
                generation = current;
            }
            if (now < deadline) {
                poll_at = now + 100;
                return {.wait=true};
            }
        }
        reset();
        return {.warning="Không tìm thấy NPC tương ứng!"};
    }
    reset();
    if ((hero-row->point).length() <= 50) return {.npc=row->id};
    return {.approach=row->id,.goal=approach_point(hero,row->point),.fallback=row->point};
}

void QuestResident::resume(ActorId id, std::int64_t current, Position goal) {
    selected = id;
    generation = current;
    destination = goal;
}

const Resident* NpcShortcut::nearest(Residents units, Position hero) {
    const Resident* found = nullptr;
    float best = std::numeric_limits<float>::infinity();
    for (auto& row : units) {
        auto distance = (hero-row.point).length();
        if (distance <= 100 && distance < best) {
            best = distance;
            found = &row;
        }
    }
    return found;
}

Interaction NpcShortcut::step(const InteractionState& s, const Navigation& terrain,
                               std::int64_t now, ActorId clicked) {
    bool inactive = !s.playing || !s.online || s.frozen;
    if (inactive || generation != s.generation) {
        target.reset();
        approaching = clicked = scan_at = 0;
        generation = s.generation;
        if (inactive) return {};
    }
    // A tap was made against the label displayed before this frame's scan.
    if (!target || target->id != clicked) clicked = 0;
    if (now >= scan_at) {
        target.reset();
        if (auto nearest_unit = nearest(s.labels.value_or(s.units),s.hero)) target = *nearest_unit;
        scan_at = now + 1000;
    }
    if (!clicked && !approaching) return {};
    if (!s.alive || s.flying) {
        approaching = 0;
        return {};
    }
    if (!clicked) {
        if (std::abs(s.intent.x) >= 1e-5f || std::abs(s.intent.y) >= 1e-5f ||
            (s.path_end && *s.path_end != destination)) {
            approaching = 0;
            return {};
        }
        if (s.path_end) return {};
        if ((s.hero-destination).length() > 1) {
            approaching = 0;
            return {};
        }
        clicked = approaching;
    }
    approaching = 0;
    for (auto& row : s.units) {
        if (row.id != clicked) continue;
        if (s.selling) return {.warning="Trong trạng thái bán hàng không thể thao tác!"};
        if (!s.steer_allowed) return {.warning="Đang trong trạng thái bị khống chế, không thể thao tác!"};
        if (s.striking || !s.ready_to_move) return {};
        Interaction action{.selected=clicked};
        if ((s.hero-row.point).length() <= 50) {
            if (s.action_allowed) action.npc = clicked;
        } else action.walk = reachable(s.hero,row.point,terrain);
        return action;
    }
    target.reset();
    return {};
}

void NpcShortcut::walked(ActorId id, Position path_end) {
    approaching = id;
    destination = path_end;
}

void Gathering::begin_quest(std::int64_t now) {
    stop_quest();
    quest = true;
    if (duration <= 0) next_click = now + 500;
}

void Gathering::stop_quest() {
    quest = false;
    resume_at = next_click = 0;
    approach = -1;
}

bool Gathering::pending_click() const { return quest && next_click > 0 && approach < 0; }
void Gathering::reset_progress() {
    text.clear();
    current = duration = 0;
}
void Gathering::clear() {
    reset_progress();
    stop_quest();
}

std::optional<Progress> Gathering::update(const GatherEvent& event, double dt) {
    if (event.kind == 2) {
        reset_progress();
        if (!pending_click()) {
            approach = -1;
            next_click = 0;
        }
    } else if (event.kind == 1) {
        duration = event.duration;
        current = event.current;
        text = event.text;
    }
    if (duration <= 0 || current > duration || !std::isfinite(duration) || !std::isfinite(current)) {
        reset_progress();
        return {};
    }
    float percent = float(current/duration)*100;
    current = float(current + dt);
    if (!(percent >= -0x1p31f && percent < 0x1p31f)) return {};
    return Progress{text,int(percent)};
}

Interaction Gathering::tick(std::int64_t now, int code, Position hero, Residents points,
                            bool busy, const Navigation& terrain) {
    if (quest && approach < 0 && now < resume_at) return {};
    if (duration > 0 && !pending_click()) {
        next_click = 0;
        return {};
    }
    if (busy || now < next_click) return {};
    if (!next_click && approach < 0) {
        next_click = now + 500;
        return {};
    }
    // The reference sorts the candidates with List.Sort and takes the first;
    // above 16 rows its partitions differ from a linear nearest scan.
    std::vector<const Resident*> candidates;
    std::vector<double> distances;
    for (auto& row : points) {
        if (row.code != code || (approach >= 0 && row.id != approach)) continue;
        candidates.push_back(&row);
        distances.push_back((hero-row.point).length());
    }
    const Resident* selected = nullptr;
    double best = 0;
    if (!candidates.empty()) {
        auto first = distance_order(distances).front();
        selected = candidates[first];
        best = distances[first];
    }
    if (quest) {
        if (approach < 0) resume_at = now + 1000;
        next_click = 0;
    } else next_click = now + 1500;
    approach = -1;
    if (!selected) return {.warning="Không tìm thấy mục tiêu nào xung quanh!"};
    if (best <= 50) return {.collect=selected->id};
    auto goal = reachable(hero,selected->point,terrain);
    if (!goal) return {.warning="Vị trí này không đến được!"};
    approach = selected->id;
    next_click = now;
    return {.walk=goal};
}
} // namespace ktmcore::gameplay
