#pragma once
#include <ktmcore/gameplay/combat_run.hpp>

namespace ktmcore::gameplay {
struct Monster {
    ActorId id{};
    Position point{};
    std::int64_t hp{};
    int code{}, camp{}, type{};
    std::optional<Position> live{};
    bool eligible(int ours) const;
};
// The relation layer supplies the snapshot flags in scene enumeration order.
struct Player {
    ActorId id{};
    std::int64_t hp{};
    Position point{};
    int element{};
    bool dead{}, nearby{}, alive{}, attackable{};
};
struct TargetRules {
    bool elemental{}, pk_health{}, farm_health{}, normal_only{}, rotate{};
};
struct Population {
    std::span<const Monster> monsters{};
    std::span<const Player> players{};
    Position hero{};
    int camp{}, element{};
    bool allowed{};
    TargetRules rules{};
    const Monster* monster(ActorId id) const;
    const Player* player(ActorId id) const;
    std::int64_t life(ActorId id) const;
};

struct Aim { ActorId id = -1; Position point{}; };
struct CastResult {
    std::string warning{};
    std::optional<Position> approach{};
    int stop{}, skill{}, direction{};
    ActorId target = -1;
    Point point{};
};
class Casting {
public:
    bool directional{}, waiting{};
    ActorId selected = -1;
    int pending = -1, chasing = -1, radius{};
    void reset();
    std::string resolve(int code);
    ActorId closest(const Population& data) const;
    Aim choose_target(const Skill& skill, const Population& data, bool training, bool find_nearest) const;
    CastResult prepare(int id, const CombatSkills& data, const Population& scene,
                       int direction, bool again, bool stall, ActorId ally = -1,
                       std::optional<Aim> peer = {}, bool ignore_target = false);
};

// Indexes of the distances in the order the reference List.Sort leaves them,
// with the truncated distance comparison used for every target list.
std::vector<std::size_t> distance_order(std::span<const double> distances);

using Exclusions = std::unordered_set<ActorId>;
class AutoTarget {
public:
    ActorId attacker = -1, queued = -1, last = -1, failed = -1;
    std::int64_t until{}, hp{}, changed{};
    Exclusions ignored, hit;
    int attempts{};
    void reset();
    void force(std::int64_t now, ActorId id, const Population& data, bool enabled, bool quest);
    void remember(std::int64_t now, ActorId id, std::int64_t life);
    void path_failed(ActorId id, bool active);
    void advance(std::int64_t now);
    static ActorId search(const Population& data, int radius, bool pk, bool only_players,
                          int code, const Exclusions& exclude, ActorId skip);
    ActorId find(const Population& data, bool pk, int radius = -1,
                 const Exclusions& exclude = {}, ActorId skip = -1);
    ActorId choose(std::int64_t now, const Population& data, bool pk, int radius);
    ActorId replace_target(std::int64_t now, const Population& data, bool pk);
};

struct HuntResult {
    bool stop{}, report{};
    ActorId attack = -1;
};
struct Recovery {
    ActorId target;
    std::int64_t previous_hp, current_hp, elapsed;
    int loops;
    bool moving, timeout, blocked;
};
class Hunt {
public:
    std::int64_t next_attack{}, report_at = -1, changed{}, hp{};
    ActorId assigned = -1, failed = -1;
    std::optional<Position> previous;
    int stationary{};
    Exclusions ignored;
    std::function<void(Recovery)> diagnostics;
    static bool recover(std::int64_t elapsed, int loops, bool failed);
    void path_failed(ActorId id);
    void clear();
    ActorId target(const Population& data, int code, const Exclusions& exclude = {}, int radius = -1) const;
    HuntResult tick(std::int64_t now, bool done, bool objective_monster, int code,
                    const Population& data, bool busy, bool moving = false, int radius = -1);
    ActorId replace_target(std::int64_t now, const Population& data, int code);
};
} // namespace ktmcore::gameplay
