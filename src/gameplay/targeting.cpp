#include <ktmcore/gameplay/targeting.hpp>
#include <algorithm>
#include <bit>

namespace ktmcore::gameplay {
namespace {
constexpr double range = 800;
struct Candidate {
    ActorId id = -1;
    std::int64_t hp{};
    double distance{};
    bool conquers{}, player{}, matches{};
};

bool nearer(const Candidate& a, const Candidate& b) {
    return b.id == -1 || a.distance-b.distance <= -1;
}

bool prefer(const Candidate& a, const Candidate& b, bool elemental, bool health) {
    if (b.id == -1) return true;
    if (elemental && a.conquers != b.conquers) return !a.conquers;
    if (health && a.hp != b.hp) return elemental ? a.hp > b.hp : a.hp < b.hp;
    return false; // Stable priority ties preserve the distance ordering.
}

// List.Sort on the reference Mono runtime is unstable above 16 entries.
// The truncated distance comparison is not a strict weak ordering, so
// std::sort cannot reproduce this ordering (including fractional ties).
using Rows = std::vector<Candidate>;
bool less_distance(const Candidate& a, const Candidate& b) {
    return float(a.distance) - float(b.distance) <= -1.0f;
}

void sift(Rows& rows, int start, int count, int i) {
    while (2*i+1 < count) {
        int child = 2*i+1;
        if (child+1 < count && less_distance(rows[start+child],rows[start+child+1])) ++child;
        if (!less_distance(rows[start+i],rows[start+child])) break;
        std::swap(rows[start+i],rows[start+child]);
        i = child;
    }
}

void order(Rows& rows, int lo, int hi, int depth) {
    auto compare_swap = [&](int a, int b) {
        if (less_distance(rows[b],rows[a])) std::swap(rows[a],rows[b]);
    };
    while (lo < hi) {
        int n = hi-lo+1;
        if (n <= 16) {
            if (n == 3) {
                compare_swap(lo,lo+1);
                compare_swap(lo,hi);
                compare_swap(lo+1,hi);
            } else {
                for (int i = lo+1; i <= hi; ++i)
                    for (int j = i; j > lo && less_distance(rows[j],rows[j-1]); --j)
                        std::swap(rows[j],rows[j-1]);
            }
            return;
        }
        if (depth-- == 0) {
            for (int i = n/2-1; i >= 0; --i) sift(rows,lo,n,i);
            for (int i = n-1; i > 0; --i) {
                std::swap(rows[lo],rows[lo+i]);
                sift(rows,lo,i,0);
            }
            return;
        }
        int mid = lo+(hi-lo)/2;
        compare_swap(lo,mid);
        compare_swap(lo,hi);
        compare_swap(mid,hi);
        std::swap(rows[mid],rows[hi-1]);
        int left = lo, right = hi-1;
        for (;;) {
            while (less_distance(rows[++left],rows[hi-1])) {}
            while (less_distance(rows[hi-1],rows[--right])) {}
            if (left >= right) break;
            std::swap(rows[left],rows[right]);
        }
        std::swap(rows[left],rows[hi-1]);
        order(rows,left+1,hi,depth);
        hi = left-1;
    }
}

bool normal(int type) { return type == 0 || type == 5 || type == 6 || type == 8 || type == 9; }
}

std::vector<std::size_t> distance_order(std::span<const double> distances) {
    Rows rows(distances.size());
    for (std::size_t i = 0; i < distances.size(); ++i) {
        rows[i].id = ActorId(i);
        rows[i].distance = distances[i];
    }
    order(rows,0,int(rows.size())-1,2*std::bit_width(rows.size()));
    std::vector<std::size_t> result;
    result.reserve(rows.size());
    for (auto& row : rows) result.push_back(std::size_t(row.id));
    return result;
}

bool Monster::eligible(int ours) const { return hp > 0 && camp != -1 && camp != ours && type != 10; }

const Monster* Population::monster(ActorId id) const {
    auto it = std::find_if(monsters.begin(),monsters.end(),[&](auto& m){ return m.id == id; });
    return it == monsters.end() ? nullptr : &*it;
}

const Player* Population::player(ActorId id) const {
    auto it = std::find_if(players.begin(),players.end(),[&](auto& p){ return p.id == id; });
    return it == players.end() ? nullptr : &*it;
}

std::int64_t Population::life(ActorId id) const {
    if (auto m = monster(id)) return m->hp;
    if (auto p = player(id)) return p->hp;
    return 0;
}

void Casting::reset() { *this = {}; }

std::string Casting::resolve(int code) {
    waiting = false;
    if (code == 2 || code == 7 || code == 9) selected = -1;
    switch (code) {
        case 1: return "Không có đỗi tượng xuất chiêu!";
        case 2: return "Mục tiêu không nằm trong phạm vi!";
        case 3: return "Nội lực không đủ!";
        case 4: return "Không có kỹ năng tương ứng!";
        case 5: return "Kỹ năng bị động không thể sử dụng!";
        case 6: return "Kỹ năng chưa sẵn sàng!";
        case 7: return "Không có mục tiêu!";
        case 8: return "Không tìm thấy thông tin đạn!";
        case 9: return "Không thể tấn công mục tiêu trong trạng thái hòa bình!";
        case 12: return "Không thể sử dụng kỹ năng khi đang trong trạng thái bị khống chế!";
        case 13: return "Không thể sử dụng kỹ năng này trong trạng thái cưỡi!";
        case 14: return "Vũ khí không thích hợp!";
        case 15: return "Môn phái không thích hợp!";
        case 16: return "Hệ phái không thích hợp!";
        default: return {};
    }
}

ActorId Casting::closest(const Population& data) const {
    if (auto unit = data.monster(selected); unit && unit->eligible(data.camp)) return selected;
    Candidate nearest;
    for (const auto& mob : data.monsters) {
        if (!mob.eligible(data.camp)) continue;
        Candidate c{mob.id,mob.hp,(data.hero-mob.point).length()};
        if (c.distance <= range && nearer(c,nearest)) nearest = c;
    }
    return nearest.id;
}

Aim Casting::choose_target(const Skill& skill, const Population& data, bool training, bool find_nearest) const {
    Aim chosen;
    bool valid = false;
    bool revive = skill.target == "revivable";
    if (auto p = data.player(selected); p && p->nearby) {
        chosen = {selected,p->point};
        valid = p->alive != revive && (data.allowed && p->attackable) != revive;
    } else if (auto mob = data.monster(selected)) {
        chosen = {selected,mob->live.value_or(mob->point)};
        valid = !revive && mob->eligible(data.camp);
    }
    if (valid && training) return chosen;
    if (!valid && (!find_nearest || skill.type == 2)) return revive ? chosen : Aim{};
    Aim nearest;
    double distance = range;
    if (data.allowed) {
        for (auto& p : data.players) {
            if (!p.alive || !p.nearby || !p.attackable) continue;
            double gap = (data.hero-p.point).length();
            if (gap <= distance && (nearest.id == -1 || gap-distance <= -1)) {
                nearest = {p.id,p.point};
                distance = gap;
            }
        }
    }
    if (!training && nearest.id != -1) return revive ? Aim{} : nearest;
    if (valid) return chosen;
    if (revive) return {};
    for (const auto& mob : data.monsters) {
        if (!mob.eligible(data.camp)) continue;
        auto point = mob.live.value_or(mob.point);
        double gap = (data.hero-point).length();
        if (gap <= distance && (nearest.id == -1 || gap-distance <= -1)) {
            nearest = {mob.id,point};
            distance = gap;
        }
    }
    return nearest;
}

CastResult Casting::prepare(int id, const CombatSkills& data, const Population& scene,
                            int direction, bool again, bool stall, ActorId ally,
                            std::optional<Aim> peer, bool ignore_target) {
    if (waiting) return {};
    if (data.bars[0] <= 0) return {.warning="Các hạ đã tử nạn, không thể sử dụng kỹ năng!"};
    if (stall) return {.warning="Trong trạng thái bán hàng không thể sử dụng kỹ năng!"};
    auto skill = data.book.skill(id);
    if (!skill) return {.warning="Kỹ năng không tồn tại!"};
    if (cooling(data.learned,id,data.now)) return {.warning="Kỹ năng đang trong trạng thái phục hồi!"};
    auto row = learned_skill(data.learned,id);
    int level = row ? row->effective() : 0;
    if (level <= 0 || level > 100) return {.warning="Dữ liệu kỹ năng không tồn tại!"};
    auto reason = data.book.resources(*skill,level,data.bars);
    if (reason.empty()) reason = skill->validate(data.school);
    if (!reason.empty()) return {.warning=std::move(reason)};
    ActorId target = -1;
    if (!ignore_target && skill->needs_target()) {
        if (ally >= 0 && (id == 98 || id == 110)) target = ally;
        else {
            Position point;
            if (peer) {
                selected = peer->id;
                if (selected == -1) return {.warning="Không tìm thấy mục tiêu xung quanh!"};
                point = peer->point;
            } else {
                if (skill->type != 2 && skill->target != "revivable") selected = closest(scene);
                auto mob = scene.monster(selected);
                if (!mob || selected == -1) return {.warning="Không tìm thấy mục tiêu xung quanh!"};
                point = mob->point;
            }
            auto stats = data.book.properties(id,level);
            radius = stats.contains(1301) ? stats.at(1301).values[0] : skill->radius;
            double distance = (scene.hero-point).length();
            if (distance > double(radius)+(again ? 100 : 0)) {
                chasing = id;
                return {.approach=point,.stop=radius > 20 ? radius-20 : 0};
            }
            if (distance > radius) selected = -1;
            target = selected;
        }
    }
    auto pos = scene.hero.truncate();
    if (!pos) return {};
    waiting = true;
    return {.skill=id,.direction=direction,.target=target,.point=*pos};
}

void AutoTarget::reset() { *this = {}; }
void AutoTarget::force(std::int64_t now, ActorId id, const Population& data, bool enabled, bool quest) {
    if (!enabled || quest) return;
    if (auto player = data.player(id); player && player->hp > 0 && !player->dead) {
        attacker = id;
        until = now+20000;
        remember(now,id,player->hp);
    }
}

void AutoTarget::remember(std::int64_t now, ActorId id, std::int64_t life) {
    last = id;
    hp = life;
    changed = now;
    failed = -1;
}

void AutoTarget::path_failed(ActorId id, bool active) {
    if (active && id == last) failed = id;
}

void AutoTarget::advance(std::int64_t now) {
    if (attacker != -1 && now >= until) attacker = -1;
}

ActorId AutoTarget::search(const Population& data, int radius, bool pk, bool only_players,
                           int code, const Exclusions& exclude, ActorId skip) {
    bool elemental = pk && data.rules.elemental;
    bool health = pk ? data.rules.pk_health : data.rules.farm_health;
    // MainGame enumerates other players before monsters. Alive and attackable
    // are scene validity checks. The caller's predicate only runs after sorting.
    Rows rows;
    rows.reserve(data.players.size()+data.monsters.size());
    if (data.allowed) {
        constexpr int conquers[] = {0,2,5,4,1,3};
        for (auto& p : data.players) {
            if (!p.alive || !p.nearby || !p.attackable) continue;
            bool beats = data.element >= 0 && data.element < 6 && conquers[data.element] == p.element;
            rows.push_back({p.id,p.hp,(data.hero-p.point).length(),beats,true,code<=0});
        }
    }
    for (auto& mob : data.monsters) {
        if (!mob.eligible(data.camp)) continue;
        bool matches = code > 0 ? mob.code == code : !data.rules.normal_only || normal(mob.type);
        rows.push_back({mob.id,mob.hp,(data.hero-mob.live.value_or(mob.point)).length(),
                        false,false,!only_players && matches});
    }
    order(rows,0,int(rows.size())-1,2*std::bit_width(rows.size()));
    Candidate target, nearest;
    for (const auto& row : rows) {
        if (!row.matches || row.id == skip || exclude.contains(row.id)) continue;
        if (nearest.id == -1 && row.distance <= range) nearest = row;
        if (row.distance > radius) continue;
        if ((pk && (elemental || health) && !row.player) || (!pk && health && row.player)) continue;
        if (prefer(row,target,elemental,health)) target = row;
    }
    return target.id != -1 ? target.id : nearest.id;
}

ActorId AutoTarget::find(const Population& data, bool pk, int radius,
                         const Exclusions& exclude, ActorId skip) {
    if (pk || attacker != -1) {
        if (auto p = data.player(attacker); attacker != -1 && p) {
            if (p->hp <= 0 || p->dead) attacker = -1;
            else if ((data.hero-p->point).length() < 600) return attacker;
        }
        auto rival = search(data,radius,pk,true,0,exclude,skip);
        if (pk || rival != -1) return rival;
    }
    return search(data,radius,false,false,0,exclude,skip);
}

ActorId AutoTarget::choose(std::int64_t now, const Population& data, bool pk, int radius) {
    advance(now);
    auto current = data.monster(last);
    auto id = !pk && current && current->hp > 0 ? last : find(data,pk,radius);
    auto life = data.life(id);
    if (id != last) remember(now,id,life);
    else if (id != -1) {
        bool progress = life > 0 && life != hp;
        if (progress) {
            ignored.clear();
            changed = now;
            hp = life;
        }
        if (!progress && (failed == id || now-changed >= interval_ms::miss)) {
            ignored.insert(id);
            id = find(data,pk,-1,ignored,last);
        } else if (progress && !pk && data.rules.rotate) {
            if (attempts > 5) {
                hit.clear();
                attempts = 0;
            }
            hit.insert(id);
            ++attempts;
            id = find(data,pk,-1,hit,last);
        }
        failed = -1;
        if (id != last) remember(now,id,data.life(id));
    }
    return id;
}

ActorId AutoTarget::replace_target(std::int64_t now, const Population& data, bool pk) {
    auto id = find(data,pk,-1,{},last);
    remember(now,id,data.life(id));
    return id;
}

bool Hunt::recover(std::int64_t elapsed, int loops, bool blocked) {
    return blocked || (elapsed >= interval_ms::miss && loops > 100);
}

void Hunt::path_failed(ActorId id) {
    if (id == assigned) failed = id;
}

void Hunt::clear() {
    next_attack = 0;
    report_at = assigned = failed = -1;
    stationary = 0;
    previous.reset();
    ignored.clear();
}

ActorId Hunt::target(const Population& data, int code, const Exclusions& exclude, int radius) const {
    if (code <= 0) return -1;
    auto current = data.monster(assigned);
    if (current && !exclude.contains(assigned) && current->code == code && current->eligible(data.camp))
        return assigned;
    return AutoTarget::search(data,radius,false,false,code,exclude,-1);
}

HuntResult Hunt::tick(std::int64_t now, bool done, bool objective_monster, int code,
                      const Population& data, bool busy, bool moving, int radius) {
    if (done || report_at >= 0) {
        if (report_at < 0) {
            report_at = now+1000;
            return {.stop=true};
        }
        if (now >= report_at) {
            clear();
            return {.report=true};
        }
        return {};
    }
    if (busy || now < next_attack || !objective_monster) return {};
    next_attack = now + interval_ms::loop;
    stationary = previous == data.hero ? std::min(stationary+1,101) : 0;
    previous = data.hero;
    auto next = target(data,code,{},radius);
    if (next >= 0 && next == assigned) {
        auto current = data.life(next);
        bool progress = current != hp;
        if (progress) {
            changed = now;
            ignored.clear();
        }
        auto elapsed = now-changed;
        bool blocked = failed == assigned && !progress;
        failed = -1;
        bool stuck = recover(elapsed,stationary,blocked);
        if (stuck || (elapsed >= interval_ms::miss && !moving)) {
            if (stuck) {
                if (diagnostics) diagnostics({assigned,hp,current,elapsed,stationary,moving,
                                              recover(elapsed,stationary,false),blocked});
                stationary = 0;
            }
            ignored.insert(assigned);
            next = target(data,code,ignored);
        }
    }
    if (next != assigned) {
        changed = now;
        failed = -1;
        assigned = next;
    }
    if (assigned < 0) return {};
    hp = data.life(assigned);
    return {.attack=assigned};
}

ActorId Hunt::replace_target(std::int64_t now, const Population& data, int code) {
    assigned = target(data,code,{assigned});
    changed = now;
    failed = -1;
    hp = data.life(assigned);
    return assigned;
}
} // namespace ktmcore::gameplay
