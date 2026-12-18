#pragma once
#include <ktmcore/gameplay/targeting.hpp>

namespace ktmcore::gameplay {
struct Resident {
    ActorId id{};
    int code{};
    Position point{};
    std::string name;
};
using Residents = std::span<const Resident>;

struct Interaction {
    bool wait{};
    std::string warning{};
    std::optional<ActorId> npc{}, approach{}, collect{}, selected{};
    std::optional<Position> goal{}, fallback{}, walk{};
};

struct QuestResident {
    std::int64_t deadline = -1, poll_at{}, generation = -1;
    ActorId selected = -1;
    Position destination{};
    void reset();
    static const Resident* nearest(Residents units, int code, Position hero, ActorId only = -1);
    bool interrupted(std::optional<Position> path_end, std::int64_t current) const;
    Interaction lookup(Residents units, int code, Position hero, std::int64_t current,
                       bool pickup, std::int64_t now);
    void resume(ActorId id, std::int64_t current, Position goal);
};

struct InteractionState {
    // Every resident a click can reach. The label scan uses labels when
    // given: only the residents displayed so far, in display order.
    Residents units{};
    std::optional<Residents> labels{};
    std::int64_t generation{};
    Position hero{}, intent{};
    bool playing{}, online{}, frozen{}, selling{}, alive{}, flying{};
    bool steer_allowed{}, striking{}, ready_to_move{}, action_allowed{};
    std::optional<Position> path_end{};
};
struct NpcShortcut {
    std::optional<Resident> target;
    std::int64_t generation = -1, scan_at{};
    ActorId approaching{};
    Position destination{};
    static const Resident* nearest(Residents units, Position hero);
    Interaction step(const InteractionState& state, const Navigation& terrain,
                     std::int64_t now, ActorId clicked);
    // Supply the actual last path node only after the host has accepted the walk.
    void walked(ActorId id, Position path_end);
};

struct GatherEvent {
    int kind{};
    double duration{}, current{};
    std::string text;
};
struct Progress { std::string text; int percent; };
struct Gathering {
    std::string text;
    double current{}, duration{};
    std::int64_t next_click{}, resume_at{};
    ActorId approach = -1;
    bool quest{};
    void begin_quest(std::int64_t now);
    void stop_quest();
    bool pending_click() const;
    void reset_progress();
    void clear();
    std::optional<Progress> update(const GatherEvent& event, double dt);
    Interaction tick(std::int64_t now, int code, Position hero, Residents points,
                     bool busy, const Navigation& terrain);
};
} // namespace ktmcore::gameplay
